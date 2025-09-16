/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implementation of tuner resource factory.

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"	/*for using the FILE_ID enum*/
#include "tuner_resource_factory.h"
#include "tuner_resource_instance.h"
#include "array_list.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("tuner_resource_factory.c", RCM)
/* ARRAY_LIST that includes all the tuner instances. */
AL_PRE_INIT_MACRO(TUNER_INSTANCE, MAX_TUNERS, tunerBuffer)

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

static RESOURCE_FACTORY	TunerFactory;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS TF_AddResourceInstance(
					_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource);

PRVFUNC XSTATUS TF_RemoveResourceInstance(
					_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource);

PRVFUNC XSTATUS TF_UpdateResourceInstance(
					_in_	RCM_RESOURCE_UPDATE_INFO			*p_update_info,
					_out_	RCM_RESOURCE_USES_ASSIGNMENT		*p_conf_info);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC	void TF_Init( void )
{
	/*XDEBUG_DEFINE_FUNC(TF_Init)*/

	/* Initialize the instances_list of the factory	*/
	AL_INIT_MACRO(TunerFactory.instances_list, TUNER_INSTANCE, MAX_TUNERS,
		tunerBuffer);

	/* Virtual functions assignments	*/
	TunerFactory.addInstance				= TF_AddResourceInstance;
	TunerFactory.removeInstance				= TF_RemoveResourceInstance;
	TunerFactory.getResourceInstance		= TF_GetResourceInstance;
	TunerFactory.updateResourceInstance		= TF_UpdateResourceInstance;

	/* Fields assignments	*/
	TunerFactory.type						= F_RCM_RESOURCE_TYPE_TUNER;
	TunerFactory.num_instances				= 0;
	TunerFactory.max_instances				= MAX_TUNERS;

	return;
}

/*===========================================================================*/
PUBFUNC	XSTATUS TF_GetFactory(
						_out_		RESOURCE_FACTORY		**p_factory_addr)
{
	/*XDEBUG_DEFINE_FUNC(TF_GetFactory)*/

	*p_factory_addr = &TunerFactory;
	return X_OK;
}

/*======================= Implementation of Virtual Functions ============== */

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TF_AddResourceInstance(
						_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource)
{
	XDEBUG_DEFINE_FUNC(TF_AddResourceInstance)

	XSTATUS				stat = X_ERROR;
	TUNER_INSTANCE		tuner;
	ARRAY_LIST_HANDLE	tuner_element_handle;

	/* Assert instance != tuner. */
	XDEBUG_ASSERT( p_resource->resource_identifier.resource_type == F_RCM_RESOURCE_TYPE_TUNER );
	/* Check if the factory can add another instnace.
	If num_instances => max_instances no more instance can be assigned.*/
	XERR_AB( TunerFactory.num_instances < TunerFactory.max_instances );

	/* Check that the factory doesn't have already instance with same id on same host
	and if so assert it. */
	stat = AL_GetHandleByElem(&(TunerFactory.instances_list), &RF_AL_FILTER_FUNC,
		&p_resource->resource_identifier, &tuner_element_handle);
	XERR_AB( tuner_element_handle == AL_ILLEGAL_HANDLE );

	stat = TUNER_INSTANCE_Init(p_resource, &tuner);
	XERR_AB(stat==X_OK);

#ifdef DEBUG_RESOURCES_STATE
    tuner.generic_info.state[DEBUG_OLD_STATE].assignedJob = XRCM_JOB_HANDLE_ILLEGAL;
    tuner.generic_info.state[DEBUG_OLD_STATE].pendingJob = XRCM_JOB_HANDLE_ILLEGAL;
    tuner.generic_info.state[DEBUG_OLD_STATE].max_releasing = 0;

    tuner.generic_info.state[DEBUG_NEW_STATE].assignedJob = XRCM_JOB_HANDLE_ILLEGAL;
    tuner.generic_info.state[DEBUG_NEW_STATE].pendingJob = XRCM_JOB_HANDLE_ILLEGAL;
    tuner.generic_info.state[DEBUG_NEW_STATE].max_releasing = 0;
#endif

	stat = AL_AddElem(&(TunerFactory.instances_list),
		&tuner, &tuner_element_handle);
	XERR_AB(stat==X_OK);

	/*Advance the total number of tuner instances */
	++TunerFactory.num_instances;

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS TF_GetResourceInstance(
					_in_	RCM_RESOURCE_INSTANCE_ID	instance_id,
					_in_	RCM_HOST_ID					host_id,
					_out_	RESOURCE_INSTANCE			**p_resource_instance)
{
	XDEBUG_DEFINE_FUNC(TF_GetResourceInstance)

	XSTATUS					stat = X_ERROR;
	ARRAY_LIST_HANDLE		elem_handle;
	RCM_RESOURCE_IDENTIFIER	resource_id;

	/* Check if there instances to fetch. */
	XERR_AB( TunerFactory.num_instances > 0 );

	resource_id.host_id = host_id;
	resource_id.instance_id = instance_id;
	resource_id.resource_type = F_RCM_RESOURCE_TYPE_TUNER;

	stat = AL_GetHandleByElem(&TunerFactory.instances_list,
		&RF_AL_FILTER_FUNC,&resource_id, &elem_handle);
	XERR_AB(stat==X_OK);

	stat = AL_GET_ELEM(&TunerFactory.instances_list, elem_handle,
		p_resource_instance);
	XERR_AB(stat==X_OK);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TF_RemoveResourceInstance(
							_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource)
{
	XDEBUG_DEFINE_FUNC(TF_RemoveResourceInstance)

	XSTATUS				stat = X_ERROR;
	ARRAY_LIST_HANDLE	elem_handle;

	/* Assert if instance != tuner. */
	XDEBUG_ASSERT( p_resource->resource_identifier.resource_type == F_RCM_RESOURCE_TYPE_TUNER );

	/* Check if there instances to remove. */
	XERR_AB( TunerFactory.num_instances > 0 );

	stat = AL_GetHandleByElem(&TunerFactory.instances_list,
		&RF_AL_FILTER_FUNC,	&p_resource->resource_identifier, &elem_handle);
	XERR_AB( elem_handle == AL_ILLEGAL_HANDLE );
	XERR_AB(stat==X_OK);

	stat = AL_RemoveElem(&TunerFactory.instances_list, elem_handle);
	XERR_AB(stat==X_OK);

	/*update the counter for instances ID	*/
	--TunerFactory.num_instances;

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TF_UpdateResourceInstance(
					_in_	RCM_RESOURCE_UPDATE_INFO			*p_update_info,
					_out_	RCM_RESOURCE_USES_ASSIGNMENT		*p_conf_info)
{
	XDEBUG_DEFINE_FUNC(TF_UpdateResourceInstance)
	
	XSTATUS								stat = X_OK;
	ARRAY_LIST_HANDLE					elem_handle;
	TUNER_INSTANCE						*p_tuner;
	int									num_tuners = 0;

	switch ( p_update_info->event )
	{
		case E_RCM_RESOURCE_UPDATE_EVENT_DISABLED:
			/* disable the the tuner instance with that was the last to be enabled (with the highest instance id) */
			stat = RCM_PROJ_GetNumEnabledTuners(&num_tuners);
			XERR_AB(stat==X_OK);
			if(num_tuners < 1 )
			{
				XDEBUG_LOW_REPORT_1( 0u, "There is no enable tuenr that can be disable, num_enabled_tuners = %d",num_tuners);
			}
			else
			{
				stat = AL_GetHandleByElem(&TunerFactory.instances_list,
					&RF_AL_FILTER_FUNC,&(p_update_info->resource_identifier), &elem_handle);
				XERR_AB(stat==X_OK);

				stat = AL_GET_ELEM(&TunerFactory.instances_list, elem_handle,
									&p_tuner);
				
				p_tuner->generic_info.is_enable = XFALSE;

				XDEBUG_LOW_REPORT_1( 0u, "Tuner instance %d is now disable", p_update_info->resource_identifier.instance_id );
			}
			break;

		case E_RCM_RESOURCE_UPDATE_EVENT_ENABLED:
				/* Enable the next available tuner instance */

				stat = AL_GetHandleByElem(&TunerFactory.instances_list,
					&RF_AL_FILTER_FUNC,&(p_update_info->resource_identifier), &elem_handle);
				XERR_AB(stat==X_OK);

				stat = AL_GET_ELEM(&TunerFactory.instances_list, elem_handle,
					&p_tuner);
				p_tuner->generic_info.is_enable = XTRUE;
				p_tuner->tuner_type = p_update_info->specific_info.tuner_info.tuner_type;

				XDEBUG_LOW_REPORT_1(0u, "Tuner instance %d is now enable", p_update_info->resource_identifier.instance_id );
		
			break;
		case E_RCM_RESOURCE_UPDATE_EVENT_UNDEF:
		case E_RCM_RESOURCE_UPDATE_EVENT_PASSED_THRESHOLD:
		case E_RCM_RESOURCE_UPDATE_EVENT_LAST:
			XDEBUG_ASSERT_ZERO("Incorrect event in tuner update resource context");
	}

	
	
	//	XDEBUG_ASSERT_ZERO("No updates for tuner");
	XDEBUG_EXIT_POINT;
	return stat;
}

/*=================== End Of Implementation of Virtual Functions =========== */


/*=========================== E O F =========================================*/
