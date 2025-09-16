/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implementation of IP resource factory.

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"	/*for using the FILE_ID enum*/
#include "ip_resource_factory.h"
#include "ip_resource_instance.h"
#include "array_list.h"
#include "rcm_proj_defs.h"
#include "xdebug_ng.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("ip_resource_factory.c", RCM)
/* ARRAY_LIST that includes all the ip instances. */
AL_PRE_INIT_MACRO(IP_INSTANCE, MAX_IP, ipBuffer)

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

static RESOURCE_FACTORY	IpFactory;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS IP_AddResourceInstance(
					_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource);

PRVFUNC XSTATUS IP_RemoveResourceInstance(
					_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource);

PRVFUNC XSTATUS IP_UpdateResourceInstance(
					_in_	RCM_RESOURCE_UPDATE_INFO			*p_update_info,
					_out_	RCM_RESOURCE_USES_ASSIGNMENT		*p_conf_info);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC	void IP_Init( void )
{
	/* Initialize the instances_list of the factory	*/
	AL_INIT_MACRO(IpFactory.instances_list, IP_INSTANCE, MAX_IP,
		ipBuffer);

	/* Virtual functions assignments	*/
	IpFactory.addInstance				= IP_AddResourceInstance;
	IpFactory.removeInstance			= IP_RemoveResourceInstance;
	IpFactory.getResourceInstance		= IP_GetResourceInstance;
	IpFactory.updateResourceInstance	= IP_UpdateResourceInstance;

	/* Fields assignments	*/
	IpFactory.type						= F_RCM_RESOURCE_TYPE_IP;
	IpFactory.num_instances				= 0;
	IpFactory.max_instances				= MAX_IP;

	return;
}

/*===========================================================================*/
PUBFUNC	XSTATUS IP_GetFactory(
						_out_		RESOURCE_FACTORY		**p_factory_addr)
{
	*p_factory_addr = &IpFactory;
	return X_OK;
}

/*======================= Implementation of Virtual Functions ============== */

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IP_AddResourceInstance(
						_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource)
{
	XDEBUG_DEFINE_FUNC(IP_AddResourceInstance)

	XSTATUS				stat = X_ERROR;
	IP_INSTANCE			ip;
	ARRAY_LIST_HANDLE	ip_element_handle;

	/* Assert instance != ip. */
	XDEBUG_ASSERT( p_resource->resource_identifier.resource_type == F_RCM_RESOURCE_TYPE_IP );
	/* Check if the factory can add another instnace.
	If num_instances => max_instances no more instance can be assigned.*/
	XERR_AB( IpFactory.num_instances < IpFactory.max_instances );

	/* Check that the factory doesn't have already instance with same id on same host
	and if so assert it. */
	stat = AL_GetHandleByElem(&(IpFactory.instances_list), &RF_AL_FILTER_FUNC,
		&p_resource->resource_identifier, &ip_element_handle);
	XDEBUG_ASSERT( ip_element_handle == AL_ILLEGAL_HANDLE );

	stat = IP_INSTANCE_Init(p_resource, &ip);
	XERR_AB(stat==X_OK);

	stat = AL_AddElem(&(IpFactory.instances_list),
		&ip, &ip_element_handle);
	XERR_AB(stat==X_OK);

	/*Advance the total number of ip instances */
	++IpFactory.num_instances;

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS IP_GetResourceInstance(
					_in_	RCM_RESOURCE_INSTANCE_ID	instance_id,
					_in_	RCM_HOST_ID					host_id,
					_out_	RESOURCE_INSTANCE			**p_resource_instance)
{
	XDEBUG_DEFINE_FUNC(IP_GetResourceInstance)

	XSTATUS					stat = X_ERROR;
	ARRAY_LIST_HANDLE		elem_handle;
	RCM_RESOURCE_IDENTIFIER	resource_id;

	/* Check if there instances to fetch. */
	XERR_AB( IpFactory.num_instances > 0 );

	resource_id.host_id = host_id;
	resource_id.instance_id = instance_id;
	resource_id.resource_type = F_RCM_RESOURCE_TYPE_IP;

	stat = AL_GetHandleByElem(&IpFactory.instances_list,
		&RF_AL_FILTER_FUNC,&resource_id, &elem_handle);
	XERR_AB(stat==X_OK);

	stat = AL_GET_ELEM(&IpFactory.instances_list, elem_handle,
		p_resource_instance);
	XERR_AB(stat==X_OK);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IP_RemoveResourceInstance(
							_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource)
{
	XDEBUG_DEFINE_FUNC(IP_RemoveResourceInstance)

	XSTATUS				stat = X_ERROR;
	ARRAY_LIST_HANDLE	elem_handle;

	/* Assert if instance != ip. */
	XDEBUG_ASSERT( p_resource->resource_identifier.resource_type == F_RCM_RESOURCE_TYPE_IP );

	/* Check if there instances to remove. */
	XERR_AB( IpFactory.num_instances > 0 );

	stat = AL_GetHandleByElem(&IpFactory.instances_list,
		&RF_AL_FILTER_FUNC,	&p_resource->resource_identifier, &elem_handle);
	XERR_AB( elem_handle == AL_ILLEGAL_HANDLE );
	XERR_AB(stat==X_OK);

	stat = AL_RemoveElem(&IpFactory.instances_list, elem_handle);
	XERR_AB(stat==X_OK);

	/*update the counter for instances ID	*/
	--IpFactory.num_instances;

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IP_UpdateResourceInstance(
					_in_	RCM_RESOURCE_UPDATE_INFO			*p_update_info,
					_out_	RCM_RESOURCE_USES_ASSIGNMENT		*p_conf_info)
{
	XDEBUG_DEFINE_FUNC(IP_UpdateResourceInstance)

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_update_info;
	p_rcm_un_used_var = (char*)p_conf_info;

	XDEBUG_ASSERT_ZERO("No updates for IP");
	return X_OK;
}

/*=================== End Of Implementation of Virtual Functions =========== */


/*=========================== E O F =========================================*/
