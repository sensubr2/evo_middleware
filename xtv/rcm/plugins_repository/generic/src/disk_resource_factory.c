/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implementation of disk resource factory.
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
/*for using the FILE_ID enum*/
#include "rcm_common.h"
#include "resource_factory.h"
#include "disk_resource_instance.h"
#include "rcm_proj_defs.h"
#include "array_list.h"
#include "disk_resource_factory.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("disk_resource_factory.c", RCM)
/*initialize ARRAY_LIST which includes all the disk instances
There are macros of ARRAY_LIST	*/
AL_PRE_INIT_MACRO(DISK_INSTANCE, MAX_DISK_INSTANCES, diskBuffer)

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static RESOURCE_FACTORY		DiskFactory;
static XULONG				LastDiskInstanceId = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS DF_AddResourceInstance(
					_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource);

PRVFUNC XSTATUS DF_RemoveResourceInstance(
					_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource);

PRVFUNC XSTATUS DF_GetResourceInstance(
					_in_	RCM_RESOURCE_INSTANCE_ID	id,
					_in_	RCM_HOST_ID					host_id,
					_out_	RESOURCE_INSTANCE			**p_resource_instance_addr);

PRVFUNC XSTATUS DF_UpdateResourceInstance(
					_in_	RCM_RESOURCE_UPDATE_INFO			*p_update_info,
					_out_	RCM_RESOURCE_USES_ASSIGNMENT		*p_conf_info);

PRVFUNC XSTATUS GetDiskInstanceByQuotaPart(
					_in_	XQUOTA_PART_HANDLE	quota_part_id,
					_out_	DISK_INSTANCE		**p_disk);

PUBFUNC XBOOL DF_AL_FILTER_FUNC(
								_in_		void		*elem,
								_in_		void		*payload);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC	void DF_Init( void )
{
	/* XDEBUG_DEFINE_FUNC(DF_Init) */

	/*Initialize the instances_list of the factory	*/
	AL_INIT_MACRO(DiskFactory.instances_list, DISK_INSTANCE, MAX_DISK_INSTANCES,
		diskBuffer);
	/* Virtual functions assignments	*/
	DiskFactory.addInstance					= DF_AddResourceInstance;
	DiskFactory.getResourceInstance			= DF_GetResourceInstance;
	DiskFactory.removeInstance				= DF_RemoveResourceInstance;
	DiskFactory.updateResourceInstance		= DF_UpdateResourceInstance;

	/* Fields assignments	*/
	DiskFactory.type						= F_RCM_RESOURCE_TYPE_DISK;
	DiskFactory.num_instances				= 0;
	DiskFactory.max_instances				= MAX_DISK_INSTANCES;
	
	return;
}

/*===========================================================================*/
PUBFUNC	XSTATUS DF_GetFactory(
                     _out_		RESOURCE_FACTORY		**p_factory_addr)
{
	/* XDEBUG_DEFINE_FUNC(DF_GetFactory) */

	*p_factory_addr = &DiskFactory;
	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DF_AddResourceInstance(
							_in_	RCM_RESOURCE_USES_ASSIGNMENT	  *p_resource)
{
	XDEBUG_DEFINE_FUNC(DF_AddResourceInstance)

	XSTATUS					stat = X_ERROR;
	DISK_INSTANCE			disk;
	ARRAY_LIST_HANDLE		disk_element_handle = AL_ILLEGAL_HANDLE;
	void					*p_elem;
	DISK_INSTANCE			*p_disk_instance;

	XDEBUG_ASSERT( p_resource != XNULL );
	/* Assert if instance != disk. */
	XDEBUG_ASSERT( p_resource->resource_identifier.resource_type 
		== F_RCM_RESOURCE_TYPE_DISK );

	/* Create a disk instance, including additional data from XQuota.*/
	stat = DISK_INSTANCE_Init(p_resource, &disk);
	XERR_AB(stat==X_OK);

	/* Check that the factory doesn't have already instance with same quota_id and same disk_label */
	stat = AL_GetHandleByElem(&(DiskFactory.instances_list), &DF_AL_FILTER_FUNC,
		&disk, &disk_element_handle);
	if (disk_element_handle != AL_ILLEGAL_HANDLE) {
		/* instance for this quota-part is already exist (it means that this is an external disk that is now reconnected).
		in this case - just update the new quota-part-id within the existing instance.*/
		stat = AL_GET_ELEM(&(DiskFactory.instances_list), disk_element_handle, &p_elem);
		XERR_AB(stat==X_OK);
		/*casting the element from the list into DISK_INSTANCE*/
		p_disk_instance = (DISK_INSTANCE*)(p_elem);
		p_disk_instance->quota_part_id = p_resource->resource_identifier.instance_id;
		p_disk_instance->generic_info.is_enable = XTRUE;
		/*the below fields are added because it is required to update the capabilty flag
		because sometimes already the disk instnace is added from DF_GetDiskInstance_CreateIfNotExist */
		p_disk_instance->capability_flag = disk.capability_flag;
		p_disk_instance->quota_id = disk.quota_id;
		p_disk_instance->deviceType = disk.deviceType;
		
		XDEBUG_LOW_REPORT_1(0u, "Disk instance for this quota-part already exists. Enable it and update quota-part-handle to 0x%x", p_disk_instance->quota_part_id);
	}
	else {
		/* Check if the factory can add another instnace. 
		If num_instances => max_instances no more instance can be assigned.*/
		XERR_AB( DiskFactory.num_instances < DiskFactory.max_instances );

		//set unique instance_id before adding this instance to the list
		LastDiskInstanceId++;
		disk.generic_info.resource_data.resource_identifier.instance_id = LastDiskInstanceId;

		stat = AL_AddElem(&(DiskFactory.instances_list), &disk,
			&disk_element_handle);
		XERR_AB(stat==X_OK);

			/*Advance the total number of disk instances */
		++DiskFactory.num_instances;
		XDEBUG_LOW_REPORT_5(0u, "New disk instance was added. disk-label: %s, quota-type: %d, quota-part-handle: 0x%x, instance-id: 0x%x, num instances: %d", disk.diskLabel, disk.quota_id, disk.quota_part_id, LastDiskInstanceId, DiskFactory.num_instances);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DF_RemoveResourceInstance(
						_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource)
{
	XDEBUG_DEFINE_FUNC(DF_RemoveResourceInstance)
	XSTATUS					stat = X_ERROR;
	ARRAY_LIST_HANDLE		elem_handle = AL_ILLEGAL_HANDLE;

	XDEBUG_ASSERT( p_resource != XNULL );
	/* Assert if instance != disk. */
	XDEBUG_ASSERT( p_resource->resource_identifier.resource_type == F_RCM_RESOURCE_TYPE_DISK );

	/* Check if there instances to remove. */
	XERR_AB( DiskFactory.num_instances > 0 );

	stat = AL_GetHandleByElem(&DiskFactory.instances_list,
		&RF_AL_FILTER_FUNC, &p_resource->resource_identifier, &elem_handle);
	XERR_AB( elem_handle != AL_ILLEGAL_HANDLE );
	XERR_AB(stat==X_OK);

	stat = AL_RemoveElem(&DiskFactory.instances_list, elem_handle);
	XERR_AB(stat==X_OK);

	/*update the counter for instances ID	*/
	--DiskFactory.num_instances;

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DF_GetResourceInstance(
					_in_	RCM_RESOURCE_INSTANCE_ID	instance_id,
					_in_	RCM_HOST_ID					host_id,
					_out_	RESOURCE_INSTANCE			**p_resource_instance_addr)
{
	XDEBUG_DEFINE_FUNC(DF_GetResourceInstance)

	XSTATUS					stat = X_ERROR;
	ARRAY_LIST_HANDLE		elem_handle = AL_ILLEGAL_HANDLE;
	RCM_RESOURCE_IDENTIFIER	resource_id;

	/* Check if there instances to fetch. */
	XERR_AB( DiskFactory.num_instances > 0 );

	resource_id.host_id = host_id;
	resource_id.instance_id = instance_id;
	resource_id.resource_type = F_RCM_RESOURCE_TYPE_DISK;

	stat = AL_GetHandleByElem(&DiskFactory.instances_list, 
		&RF_AL_FILTER_FUNC,	&resource_id, &elem_handle);
	XERR_AB( elem_handle != AL_ILLEGAL_HANDLE );
	XERR_AB(stat==X_OK);

	stat = AL_GET_ELEM(&DiskFactory.instances_list, elem_handle,
		p_resource_instance_addr);
	XERR_AB(stat==X_OK);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DF_UpdateResourceInstance(
	_in_	RCM_RESOURCE_UPDATE_INFO		*p_update_info,
	_out_	RCM_RESOURCE_USES_ASSIGNMENT	*p_conf_info)
{
	XDEBUG_DEFINE_FUNC(DF_UpdateResourceInstance)
	
	XSTATUS				stat = X_OK;
	RESOURCE_INSTANCE	*p_resource;
	DISK_INSTANCE		*p_disk;
	XBOOL				bInstanceFound = XFALSE;
	XBOOL				bIgnore = XFALSE;
	RCM_RESOURCE_USES_ASSIGNMENT		new_resource;

	
	XDEBUG_ASSERT(p_update_info->resource_identifier.resource_type == 
		F_RCM_RESOURCE_TYPE_DISK );
	
	/* Search for the relevant disk-instance. If instance-id was explicitly specified, use it.
	Otherwise - use the specified quota-part-handle - to find the corresponding disk instance */
	if (p_update_info->resource_identifier.instance_id != RCM_RESOURCE_INSTANCE_ID_ILLEGAL) {
		stat = DiskFactory.getResourceInstance(
			p_update_info->resource_identifier.instance_id,
			p_update_info->resource_identifier.host_id, &p_resource);
		XERR_AB(stat==X_OK);
		p_disk = (DISK_INSTANCE*)p_resource;
		bInstanceFound = XTRUE;
	}
	else {
		if (p_update_info->specific_info.disk_info.quota_part_handle != XQUOTA_PART_ILLEGAL) {
			/*	Search for disk-instance according to xquota-part-id */
			stat = GetDiskInstanceByQuotaPart(p_update_info->specific_info.disk_info.quota_part_handle,&p_disk);
			if (stat == X_OK) {
				bInstanceFound = XTRUE;
			}
		}
		else {
			/* Some update notification are triggered on a whole disk and not on a quota-part. such notifications
			are now meaningless. so if the quota-part is illegal - update request is ignored. */
			bIgnore = XTRUE;
			XDEBUG_HIGH_REPORT_0(0u, "Illegal instance-id and quota-part. ignoring update request");			
		}
	}

	if (!bIgnore) {
		switch ( p_update_info->event )
		{
			case E_RCM_RESOURCE_UPDATE_EVENT_PASSED_THRESHOLD:
				if (bInstanceFound) {
					/* Raise a conflict */
					p_conf_info->resource_identifier = p_update_info->resource_identifier;
					p_conf_info->resource_identifier.instance_id = p_disk->generic_info.resource_data.resource_identifier.instance_id;
					p_conf_info->num_uses = 1;
					p_conf_info->use_assignments[0].resource_use.use_type 
						= E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE;
					XDEBUG_LOW_REPORT_2(0u, "Disk passed threshold: instance id 0x%x, quota-part-handle 0x%x", p_disk->generic_info.resource_data.resource_identifier.instance_id, p_disk->quota_part_id);
				}
				else {
					XDEBUG_ASSERT_ZERO("EVENT_PASSED_THRESHOLD called for illegal disk-instance. ignore.\n");     
				}
				break;

			case E_RCM_RESOURCE_UPDATE_EVENT_DISABLED:
				if (bInstanceFound) {
					/* Just disable the instance, without removing it */
					p_disk->generic_info.is_enable = XFALSE;

					/* Raise a conflict */
					p_conf_info->resource_identifier = p_update_info->resource_identifier;
					p_conf_info->resource_identifier.instance_id = p_disk->generic_info.resource_data.resource_identifier.instance_id;
					p_conf_info->num_uses = 1;
					p_conf_info->use_assignments[0].resource_use.use_type 
						= E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE;
					XDEBUG_LOW_REPORT_2(0u, "Disabled disk instance id 0x%x, quota-part-handle 0x%x", p_disk->generic_info.resource_data.resource_identifier.instance_id, p_disk->quota_part_id);
				}
				else {
					XDEBUG_ASSERT_ZERO("EVENT_DISABLED called for illegal disk-instance. ignore.\n");     
				}
				break;

			case E_RCM_RESOURCE_UPDATE_EVENT_ENABLED:
				if (bInstanceFound) {
					/* instance already exists for this quota-part. just enable it */
					p_disk->generic_info.is_enable = XTRUE;
					/* Raise a conflict */
					p_conf_info->resource_identifier = p_update_info->resource_identifier;
					p_conf_info->resource_identifier.instance_id = p_disk->generic_info.resource_data.resource_identifier.instance_id;
					p_conf_info->num_uses = 1;
					p_conf_info->use_assignments[0].resource_use.use_type 
						= E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE;
					XDEBUG_LOW_REPORT_2(0u, "Enabled disk instance id 0x%x, quota-part-handle 0x%x", p_disk->generic_info.resource_data.resource_identifier.instance_id, p_disk->quota_part_id);
				}
				else {
					new_resource.resource_identifier.host_id = RCM_SINGLE_HOST; 
					new_resource.resource_identifier.instance_id = p_update_info->specific_info.disk_info.quota_part_handle;
					new_resource.resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;
					/* Add a new instance, or find instance with same properties but different quota-part-id */
					stat = DF_AddResourceInstance(&new_resource);
					XERR_AB(stat==X_OK);
					/* Raise a conflict */
					stat = GetDiskInstanceByQuotaPart(p_update_info->specific_info.disk_info.quota_part_handle,&p_disk);
					XERR_AB(stat==X_OK);
					p_conf_info->resource_identifier = p_update_info->resource_identifier;
					p_conf_info->resource_identifier.instance_id = p_disk->generic_info.resource_data.resource_identifier.instance_id;
					p_conf_info->num_uses = 1;
					p_conf_info->use_assignments[0].resource_use.use_type 
						= E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE;
				}
				break;
		
			default:
				XDEBUG_ASSERT_ZERO("Illegal updateResource enumeration\n");
				XERR_RAISE(stat, X_ERROR);
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}
/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS DISK_IDENTIFIERS_AreSame(
	_in_	DISK_INSTANCE *p_res_1,
	_in_	DISK_INSTANCE *p_res_2,
	_out_	XBOOL					*p_result)
{
	XDEBUG_DEFINE_FUNC(DISK_IDENTIFIERS_AreSame)

	/* ensuring null values */
	XDEBUG_ASSERT(p_res_1 && p_res_2 && p_result);

	/* return value init */
	*p_result = XFALSE;

	if(p_res_1->quota_id == p_res_2->quota_id &&
		strcmp((char*)(p_res_1->diskLabel), (char*)(p_res_2->diskLabel)) == 0 &&
		p_res_1->generic_info.resource_data.resource_identifier.resource_type == p_res_2->generic_info.resource_data.resource_identifier.resource_type)
	{
		*p_result = XTRUE;
	}

	return X_OK;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XBOOL DF_AL_FILTER_FUNC(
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

	//RCM_RESOURCE_IDENTIFIER *p_ext_id = (RCM_RESOURCE_IDENTIFIER*)payload;
	DISK_INSTANCE	 *p_disk_1	= (DISK_INSTANCE*)payload;
	DISK_INSTANCE	 *p_disk_2	= (DISK_INSTANCE*)elem;

	XDEBUG_DEFINE_FUNC(DF_AL_FILTER_FUNC)

	stat = DISK_IDENTIFIERS_AreSame(
		p_disk_1, p_disk_2, &result);
	XDEBUG_ASSERT(stat == X_OK);

	USE_STAT(stat) /* avoid warning in non-debug version */

		return result;
}

PRVFUNC XSTATUS GetDiskInstanceByQuotaPart(
	_in_	XQUOTA_PART_HANDLE	quota_part_id,
	_out_	DISK_INSTANCE		**p_disk)
{
	XDEBUG_DEFINE_FUNC(GetDiskInstanceByQuotaPart)

	XSTATUS							stat = X_OK;
	XSTATUS							iter_stat = X_ERROR;
	AL_ITERATOR						*p_iterator = XNULL;
	/*Use for retrieve elements from the list.*/
	void							*p_element;
	ARRAY_LIST_HANDLE				element_handle;
	/*Pointer to current instance that is checked.*/
	DISK_INSTANCE					*p_instance;
	int i;
	XBOOL							bFound = XFALSE;

	*p_disk = XNULL;

	/* Check if the list is empty, which means that the factory has no 
	resources*/
	if (DiskFactory.instances_list.size > 0) {
		/*The instances of factory are in ArrayList. Iterator is needed in order
		to search the list. */
		iter_stat = AL_GetIterator(&(DiskFactory.instances_list),
			&p_iterator);    
		XERR_AB(iter_stat==X_OK);

		for ( i = 0; i < DiskFactory.num_instances; ++i)
		{
			stat = AL_Iterator_GetNext(p_iterator, &element_handle);
			XERR_AB(stat==X_OK);
			stat = AL_GET_ELEM(&(DiskFactory.instances_list),element_handle,
				&p_element);
			XERR_AB(stat==X_OK);

			/*casting the element from the list into DISK_INSTANCE*/
			p_instance = (DISK_INSTANCE*)(p_element);

			/* check if current instance associated with the specified quota-part */
			if (p_instance->quota_part_id == quota_part_id) {
				*p_disk = p_instance;
				bFound = XTRUE;
				break;
			}
		}
		if (!bFound) {
			stat = X_ERROR;
		}
	}
	else {
		stat = X_ERROR;
	}

	XDEBUG_EXIT_POINT;
	if ( iter_stat == X_OK )
	{
		AL_CloseIterator(p_iterator);
	}
	return stat;
}

PUBFUNC XSTATUS DF_GetDiskInstanceIdByQuotaPart(
	_in_	XQUOTA_PART_HANDLE			quota_part_id,
	_out_	RCM_RESOURCE_INSTANCE_ID	*p_disk_id)
{
	DISK_INSTANCE		*p_disk;
	XSTATUS				stat;

	stat = GetDiskInstanceByQuotaPart(quota_part_id,&p_disk);
	if (stat == X_OK) {
		*p_disk_id = p_disk->generic_info.resource_data.resource_identifier.instance_id;
	}
	else {
		*p_disk_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	}

	return stat;
}

PUBFUNC XSTATUS DF_GetInternalDiskInstanceId(
	_in_	XQUOTA_ID quota_type,
	_out_	RCM_RESOURCE_INSTANCE_ID	*p_internal_disk_id,
	_out_	XQUOTA_PART_HANDLE			*internal_disk_quota_part_id)
{
	XDEBUG_DEFINE_FUNC(DF_GetInternalDiskInstanceId)

	XSTATUS							stat = X_OK;
	XSTATUS							iter_stat = X_ERROR;
	AL_ITERATOR						*p_iterator = XNULL;
	/*Use for retrieve elements from the list.*/
	void							*p_element;
	ARRAY_LIST_HANDLE				element_handle;
	/*Pointer to current instance that is checked.*/
	DISK_INSTANCE					*p_instance;
	int i;
	XBOOL							bFound = XFALSE;

	*p_internal_disk_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	*internal_disk_quota_part_id = XQUOTA_PART_ILLEGAL;

	/* Check if the list is empty, which means that the factory has no 
	resources*/
	if (DiskFactory.instances_list.size > 0) {

		/*The instances of factory are in ArrayList. Iterator is needed in order
		to search the list. */
		iter_stat = AL_GetIterator(&(DiskFactory.instances_list),
			&p_iterator);    
		XERR_AB(iter_stat==X_OK);

		for ( i = 0; i < DiskFactory.num_instances; ++i)
		{
			stat = AL_Iterator_GetNext(p_iterator, &element_handle);
			XERR_AB(stat==X_OK);
			stat = AL_GET_ELEM(&(DiskFactory.instances_list),element_handle,
				&p_element);
			XERR_AB(stat==X_OK);

			/*casting the element from the list to DISK_INSTANCE*/
			p_instance = (DISK_INSTANCE*)(p_element);

			/* check if the device-type of the current instance is INTERNAL, and the quota-id is the required one */
			if ((p_instance->deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL) &&
				(p_instance->quota_id == quota_type)) {
				*p_internal_disk_id = p_instance->generic_info.resource_data.resource_identifier.instance_id;
				*internal_disk_quota_part_id = p_instance->quota_part_id;
				bFound = XTRUE;
				break;
			}
		}

		if (!bFound) {
			stat = X_ERROR;
		}
	}
	else {
			stat = X_ERROR;
	}

	XDEBUG_EXIT_POINT;
	if ( iter_stat == X_OK )
	{
		AL_CloseIterator(p_iterator);
	}
	return stat;
}

PUBFUNC XSTATUS DF_GetInstanceDeviceType(
	_in_	RCM_RESOURCE_INSTANCE_ID		disk_instance_id,
	_out_	XDEVMAN_LOGICAL_DEVICE_TYPE		*pDevice_type)
{
	XDEBUG_DEFINE_FUNC(DF_GetInstanceDeviceType)

	XSTATUS				stat = X_ERROR;
	RESOURCE_INSTANCE	*p_resource;
	DISK_INSTANCE		*p_disk;

	if (disk_instance_id != RCM_RESOURCE_INSTANCE_ID_ILLEGAL) {
		stat = DiskFactory.getResourceInstance(disk_instance_id, RCM_SINGLE_HOST, &p_resource);
		XERR_AB(stat==X_OK);
		p_disk = (DISK_INSTANCE*)p_resource;
		*pDevice_type = p_disk->deviceType;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS DF_GetInstanceQuotaId(
									  _in_	RCM_RESOURCE_INSTANCE_ID		disk_instance_id,
									  _out_	XQUOTA_ID						*pQuota_id)
{
	XDEBUG_DEFINE_FUNC(DF_GetInstanceQuotaId)

	XSTATUS				stat = X_ERROR;
	RESOURCE_INSTANCE	*p_resource;
	DISK_INSTANCE		*p_disk;

	if (disk_instance_id != RCM_RESOURCE_INSTANCE_ID_ILLEGAL) {
		stat = DiskFactory.getResourceInstance(disk_instance_id, RCM_SINGLE_HOST, &p_resource);
		XERR_AB(stat==X_OK);
		p_disk = (DISK_INSTANCE*)p_resource;
		*pQuota_id = p_disk->quota_id;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS DF_GetInstanceQuotaPartHandle(
	_in_	RCM_RESOURCE_INSTANCE_ID		disk_instance_id,
	_out_	XQUOTA_PART_HANDLE				*pQuota_part_handle)
{
	XDEBUG_DEFINE_FUNC(DF_GetInstanceQuotaPartHandle)

	XSTATUS				stat = X_ERROR;
	RESOURCE_INSTANCE	*p_resource;
	DISK_INSTANCE		*p_disk;

	if (disk_instance_id != RCM_RESOURCE_INSTANCE_ID_ILLEGAL) {
		stat = DiskFactory.getResourceInstance(disk_instance_id, RCM_SINGLE_HOST, &p_resource);
		XERR_AB(stat==X_OK);
		p_disk = (DISK_INSTANCE*)p_resource;
		*pQuota_part_handle = p_disk->quota_part_id;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS DF_GetInstanceCapability(
	_in_	RCM_RESOURCE_INSTANCE_ID		disk_instance_id,
	_out_	DISK_CAPABILITY_FLAG			*pCapabilityFlag)
{
	XDEBUG_DEFINE_FUNC(DF_GetInstanceCapability)

	XSTATUS				stat = X_ERROR;
	RESOURCE_INSTANCE	*p_resource;
	DISK_INSTANCE		*p_disk;

    *pCapabilityFlag = E_DISK_CAPABILITY_FLAG_INVALID;

	if (disk_instance_id != RCM_RESOURCE_INSTANCE_ID_ILLEGAL) {
		stat = DiskFactory.getResourceInstance(disk_instance_id, RCM_SINGLE_HOST, &p_resource);
		XERR_AB(stat==X_OK);
		p_disk = (DISK_INSTANCE*)p_resource;
		*pCapabilityFlag = p_disk->capability_flag;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS DF_GetActiveInstancesForQuota(
	_in_	XQUOTA_ID					quota_type,
	_out_	RCM_RESOURCE_INSTANCE_ID	*p_disk_ids_array,
	_out_	int							*num_instances)
{
	XDEBUG_DEFINE_FUNC(DF_GetActiveInstancesForQuota)

	XSTATUS							stat = X_OK;
	XSTATUS							iter_stat = X_ERROR;
	AL_ITERATOR						*p_iterator = XNULL;
	/*Use for retrieve elements from the list.*/
	void							*p_element;
	ARRAY_LIST_HANDLE				element_handle;
	/*Pointer to current instance that is checked.*/
	DISK_INSTANCE					*p_instance;
	int i;

	*num_instances = 0;

	/* Check if the list is empty, which means that the factory has no 
	resources*/
	if ( DiskFactory.instances_list.size > 0 ) {

		/*The instances of factory are in ArrayList. Iterator is needed in order
		to search the list. */
		iter_stat = AL_GetIterator(&(DiskFactory.instances_list),
			&p_iterator);    
		XERR_AB(iter_stat==X_OK);

		for ( i = 0; i < DiskFactory.num_instances; ++i)
		{
			stat = AL_Iterator_GetNext(p_iterator, &element_handle);
			XERR_AB(stat==X_OK);
			stat = AL_GET_ELEM(&(DiskFactory.instances_list),element_handle,
				&p_element);
			XERR_AB(stat==X_OK);

			/*casting the element from the list to DISK_INSTANCE*/
			p_instance = (DISK_INSTANCE*)(p_element);

			/* check if the device-type of the current instance is INTERNAL, and the quota-id is the required one */
			if ((p_instance->quota_id == quota_type) && (p_instance->generic_info.is_enable)) {
					p_disk_ids_array[*num_instances] = p_instance->generic_info.resource_data.resource_identifier.instance_id;
					*num_instances += 1;
			}
		}
	}

	XDEBUG_EXIT_POINT;
	if ( iter_stat == X_OK )
	{
		AL_CloseIterator(p_iterator);
	}
	return stat;
}

PUBFUNC XSTATUS DF_GetInstanceOnSameDisk (
	_in_	RCM_RESOURCE_INSTANCE_ID		instance_id_to_compare_disk_with,
	_in_	XQUOTA_ID						requested_quota,
	_out_	RCM_RESOURCE_INSTANCE_ID		*p_requested_instance_id)
{
	XDEBUG_DEFINE_FUNC(DF_GetInstanceOnSameDisk)

	XSTATUS							stat = X_ERROR;
	RESOURCE_INSTANCE				*p_resource;
	DISK_INSTANCE					*p_disk;
	XSTATUS							iter_stat = X_ERROR;
	AL_ITERATOR						*p_iterator = XNULL;
	/*Use for retrieve elements from the list.*/
	void							*p_element;
	ARRAY_LIST_HANDLE				element_handle;
	/*Pointer to current instance that is checked.*/
	DISK_INSTANCE					*p_instance;
	int i;

	XDEBUG_ASSERT(instance_id_to_compare_disk_with != RCM_RESOURCE_INSTANCE_ID_ILLEGAL);
	/* Check if the list is empty, which means that the factory has no 
	resources*/
	XDEBUG_ASSERT( DiskFactory.instances_list.size > 0 );

	*p_requested_instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;

	/* extract the instance of instance_id_to_compare_disk_with */
	stat = DiskFactory.getResourceInstance(instance_id_to_compare_disk_with, RCM_SINGLE_HOST, &p_resource);
	XERR_AB(stat==X_OK);
	p_disk = (DISK_INSTANCE*)p_resource;

	/*Search in instances-list for an instance with same disk-label and with the specified quota-part */
	iter_stat = AL_GetIterator(&(DiskFactory.instances_list),
		&p_iterator);    
	XERR_AB(iter_stat==X_OK);

	for ( i = 0; i < DiskFactory.num_instances; ++i)
	{
		stat = AL_Iterator_GetNext(p_iterator, &element_handle);
		XERR_AB(stat==X_OK);
		stat = AL_GET_ELEM(&(DiskFactory.instances_list),element_handle,
			&p_element);
		XERR_AB(stat==X_OK);

		/*casting the element from the list to DISK_INSTANCE*/
		p_instance = (DISK_INSTANCE*)(p_element);

		if ((p_instance->quota_id == requested_quota) && (strcmp((char*)(p_instance->diskLabel), (char*)(p_disk->diskLabel)) == 0)) {
			*p_requested_instance_id = p_instance->generic_info.resource_data.resource_identifier.instance_id;
			break;
		}
	}

	XDEBUG_EXIT_POINT;
	if ( iter_stat == X_OK )
	{
		AL_CloseIterator(p_iterator);
	}
	return stat;
}

PUBFUNC XSTATUS DF_GetInstanceOnDifferntDisk (
	_in_	XQUOTA_PART_HANDLE		        quota_part_handle,
	_in_	XQUOTA_ID						requested_quota,
	_out_	RCM_RESOURCE_INSTANCE_ID		*p_requested_instance_id)
{
	XDEBUG_DEFINE_FUNC(DF_GetInstanceOnSameDisk)

	XSTATUS							stat = X_ERROR;
	XSTATUS							iter_stat = X_ERROR;
	AL_ITERATOR						*p_iterator = XNULL;
	/*Use for retrieve elements from the list.*/
	void							*p_element;
	ARRAY_LIST_HANDLE				element_handle;
	/*Pointer to current instance that is checked.*/
	DISK_INSTANCE					*p_instance;
	int i;

	/* Check if the list is empty, which means that the factory has no 
	resources*/
	XDEBUG_ASSERT( DiskFactory.instances_list.size > 0 );

	/*Search in instances-list for an instance with same disk-label and with the specified quota-part */
	iter_stat = AL_GetIterator(&(DiskFactory.instances_list),
		&p_iterator);    
	XERR_AB(iter_stat==X_OK);

	for ( i = 0; i < DiskFactory.num_instances; ++i)
	{
		stat = AL_Iterator_GetNext(p_iterator, &element_handle);
		XERR_AB(stat==X_OK);
		stat = AL_GET_ELEM(&(DiskFactory.instances_list),element_handle,
			&p_element);
		XERR_AB(stat==X_OK);

		/*casting the element from the list to DISK_INSTANCE*/
		p_instance = (DISK_INSTANCE*)(p_element);

    /*find the external disk insatance id for which the DSC to be checked,need to compare
    with the passed quota part handle and quota id*/
		if ((p_instance->quota_id == requested_quota) && (p_instance->quota_part_id == quota_part_handle)) {
			*p_requested_instance_id = p_instance->generic_info.resource_data.resource_identifier.instance_id;
			break;
		}
	}

	XDEBUG_EXIT_POINT;
	if ( iter_stat == X_OK )
	{
		AL_CloseIterator(p_iterator);
	}
	return stat;
}


PUBFUNC XSTATUS DF_GetInstanceOnExternalDisk (
	_in_	XQUOTA_ID						requested_quota,
	_out_	RCM_RESOURCE_INSTANCE_ID		*p_requested_instance_id)
{
	XDEBUG_DEFINE_FUNC(DF_GetInstanceOnSameDisk)

	XSTATUS							stat = X_ERROR;
	XSTATUS							iter_stat = X_ERROR;
	AL_ITERATOR						*p_iterator = XNULL;
	/*Use for retrieve elements from the list.*/
	void							*p_element;
	ARRAY_LIST_HANDLE				element_handle;
	/*Pointer to current instance that is checked.*/
	DISK_INSTANCE					*p_instance;
	int i;

	/* Check if the list is empty, which means that the factory has no 
	resources*/
	XDEBUG_ASSERT( DiskFactory.instances_list.size > 0 );

	/*Search in instances-list for an instance with same disk-label and with the specified quota-part */
	iter_stat = AL_GetIterator(&(DiskFactory.instances_list),
		&p_iterator);    
	XERR_AB(iter_stat==X_OK);

	for ( i = 0; i < DiskFactory.num_instances; ++i)
	{
		stat = AL_Iterator_GetNext(p_iterator, &element_handle);
		XERR_AB(stat==X_OK);
		stat = AL_GET_ELEM(&(DiskFactory.instances_list),element_handle,
			&p_element);
		XERR_AB(stat==X_OK);

		/*casting the element from the list to DISK_INSTANCE*/
		p_instance = (DISK_INSTANCE*)(p_element);

    /*find the external disk insatance id for which the DSC to be checked,need to compare
    with the passed quota part handle and quota id*/
		if ((p_instance->quota_id == requested_quota) && (p_instance->capability_flag == E_DISK_CAPABILITY_FLAG_STORAGE_DEVICE)) {
			*p_requested_instance_id = p_instance->generic_info.resource_data.resource_identifier.instance_id;
			break;
		}
	}

	XDEBUG_EXIT_POINT;
	if ( iter_stat == X_OK )
	{
		AL_CloseIterator(p_iterator);
	}
	return stat;
}



PUBFUNC XSTATUS DF_GetDiskInstance_CreateIfNotExist(
	_in_	XQUOTA_ID					quota_type,
	_in_	XUCHAR						*disk_label,
	_out_	RCM_RESOURCE_INSTANCE_ID	*p_instance_id)
{
	XDEBUG_DEFINE_FUNC(DF_GetDiskInstance_CreateIfNotExist)

	XSTATUS							stat = X_OK;
	XSTATUS							iter_stat = X_ERROR;
	AL_ITERATOR						*p_iterator = XNULL;
	/*Use for retrieve elements from the list.*/
	void							*p_element;
	ARRAY_LIST_HANDLE				element_handle;
	/*Pointer to current instance that is checked.*/
	DISK_INSTANCE					*p_instance;
	int i;
	XBOOL							bFound = XFALSE;
	DISK_INSTANCE					disk;

	/*The instances of factory are in ArrayList. Iterator is needed in order
	to search the list. */
	iter_stat = AL_GetIterator(&(DiskFactory.instances_list),
		&p_iterator);    
	XERR_AB(iter_stat==X_OK);

	for ( i = 0; i < DiskFactory.num_instances; ++i)
	{
		stat = AL_Iterator_GetNext(p_iterator, &element_handle);
		XERR_AB(stat==X_OK);
		stat = AL_GET_ELEM(&(DiskFactory.instances_list),element_handle,
			&p_element);
		XERR_AB(stat==X_OK);

		/*casting the element from the list to DISK_INSTANCE*/
		p_instance = (DISK_INSTANCE*)(p_element);

		/* check if the device-type of the current instance is INTERNAL, and the quota-id is the required one */
		if ((p_instance->quota_id == quota_type) && (strcmp((char*)(p_instance->diskLabel), (char*)(disk_label)) == 0 )) {
			*p_instance_id = p_instance->generic_info.resource_data.resource_identifier.instance_id;
			bFound = XTRUE;
			XDEBUG_LOW_REPORT_3(0u, "Found disk instance id 0x%x with the required disk-label: %s and quota-type: %d", *p_instance_id, disk_label, quota_type);
		}
	}

	if (!bFound) {
		/* No disk-instance with the specified quota-type and disk-label exists. create one. */
		stat = DISK_INSTANCE_SemiInit(quota_type, disk_label, &disk);
		XERR_AB(stat==X_OK);

		/* Check if the factory can add another instnace. 
		If num_instances => max_instances no more instance can be assigned.*/
		XERR_AB( DiskFactory.num_instances < DiskFactory.max_instances );

		//set unique instance_id before adding this instance to the list
		LastDiskInstanceId++;
		disk.generic_info.resource_data.resource_identifier.instance_id = LastDiskInstanceId;

		stat = AL_AddElem(&(DiskFactory.instances_list), &disk,
			&element_handle);
		XERR_AB(stat==X_OK);

		/*Advance the total number of disk instances */
		++DiskFactory.num_instances;
		XDEBUG_LOW_REPORT_4(0u, "New disk instance was added. disk-label: %s, quota-type: %d, instance-id: 0x%x, num instances: %d", disk.diskLabel, disk.quota_id, LastDiskInstanceId, DiskFactory.num_instances);
		*p_instance_id = LastDiskInstanceId;
	}

	XDEBUG_EXIT_POINT;
	if ( iter_stat == X_OK )
	{
		AL_CloseIterator(p_iterator);
	}
	return stat;
}

/*===========================   E O F    ====================================*/
