/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: The disk factory is an implementation of the Resource Factory.
  It has all the abilities of resource factory.
  Its specific abilities are :
	1.Initialize itself.
	2.Expose itself to  others.

  
\*****************************************************************************/

#ifndef _DISK_RESOURCE_FACTORY_H_
#define _DISK_RESOURCE_FACTORY_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include	"resource_factory.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC	void DF_Init( void );
/*!<
  \Description: Initialize the disk factory. Allocates place to store its 
  instances and sets its virtual table of functions.
  \Returns: void.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS DF_GetFactory(
							_out_		RESOURCE_FACTORY		**p_factory_addr);
/*!<
  \Description: Return a pointer to the disk factory.
  \Parameters: 
      \- factory : Pointer to disk factory.
  \Returns: X_OK when no problems occurred
			X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL DF_AL_FILTER_FUNC(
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

/*===========================================================================*/
PUBFUNC XSTATUS DF_GetDiskInstanceIdByQuotaPart(
								_in_	XQUOTA_PART_HANDLE			quota_part_id,
								_out_	RCM_RESOURCE_INSTANCE_ID	*p_disk_id);
/*!<
\Description: Search for the disk instance associated with the specified quota-part, 
and return its instance-id.
\Parameters: 
\- quota_part_id : specific quota-part id (handle).
\- p_disk_id : pointer to the corresponding disk's instance-id 
(RCM_RESOURCE_INSTANCE_ID_ILLEGAL if no corresponding instance was found).
\Returns: X_OK when disk instance for the specified quota-part-id was found.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DF_GetInternalDiskInstanceId(
								_in_	XQUOTA_ID quota_type,
								_out_	RCM_RESOURCE_INSTANCE_ID	*p_internal_disk_id,
								_out_	XQUOTA_PART_HANDLE			*internal_disk_quota_part_id);
/*!<
\Description: Search for the disk instance represents the quota-part of the required quota-type - 
on the internal-disk, 
and return its instance-id and its quota-part-id.
\Parameters: 
\- quota_type : NETWORK/USER quota.
\- p_internal_disk_id : the returned instance-id of the required instance on the internal-disk 
	(or RCM_RESOURCE_INSTANCE_ID_ILLEGAL if the instance wasn't found).
\- internal_disk_quota_part_id : the returned quota_part_id of the required instance on the internal-disk
	(or XQUOTA_PART_ILLEGAL if the instance wasn't found).
\Returns: X_OK when the required internal-disk instance was found, X_ERROR - otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DF_GetInstanceDeviceType(
	_in_	RCM_RESOURCE_INSTANCE_ID		disk_instance_id,
	_out_	XDEVMAN_LOGICAL_DEVICE_TYPE		*pDevice_type);
/*!<
\Description: Returns the device-type of the specified disk-instance.
\Parameters: 
\- disk_instance_id : instance-id for the query.
\- pDevice_type : the returned device-type.
\Returns: X_OK when the specified disk instance was found, X_ERROR - otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DF_GetInstanceOnSameDisk (
	_in_	RCM_RESOURCE_INSTANCE_ID		instance_id_to_compare_disk_with,
	_in_	XQUOTA_ID						requested_quota,
	_out_	RCM_RESOURCE_INSTANCE_ID		*p_requested_instance_id);
/*!<
\Description: Recieves a disk-instance-id and a quota-type, and returns other disk-instance-id on the same physical disk 
of the received instance-id, associated with the requested quota-type.
\Parameters: 
\- instance_id_to_compare_disk_with : disk-instance-id, whose disk-label should be equal to the disk-label of the returned instance-id.
\- requested_quota : the returned disk-instance-id should be on this quota-type.
\- p_requested_instance_id : the returned disk-instance-id, according to the specified quota-type and disk-label.
\Returns: X_OK when the specified disk instance was found, X_ERROR - otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DF_GetInstanceOnDifferntDisk (
	_in_	XQUOTA_PART_HANDLE		        quota_part_handle,
	_in_	XQUOTA_ID						requested_quota,
	_out_	RCM_RESOURCE_INSTANCE_ID		*p_requested_instance_id);
/*!<
\Description: Recieves a quota part handle and a quota-type, and returns other disk-instance-id on the different physical disk 
for which the DSC to be checked
\Parameters: 
\- quota_part_handle : quota_part_handle,to find the disk instance id for which this quota part handle matches .
\- requested_quota : the returned disk-instance-id should be on this quota-type.
\- p_requested_instance_id : the returned disk-instance-id, according to the specified quota-type and quota part handle.
\Returns: X_OK when the specified disk instance was found, X_ERROR - otherwise.
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS DF_GetInstanceOnExternalDisk (
	_in_	XQUOTA_ID						requested_quota,
	_out_	RCM_RESOURCE_INSTANCE_ID		*p_requested_instance_id);
/*!<
\Description: Recieves  quota-type, and returns external disk-instance-id on the external physical disk 
for which the DSC to be checked
\Parameters: 
\- requested_quota : the returned disk-instance-id should be on this quota-type.
\- p_requested_instance_id : the returned disk-instance-id, according to the specified quota-type on external physical disk.
\Returns: X_OK when the specified disk instance was found, X_ERROR - otherwise.
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS DF_GetInstanceQuotaId(
	_in_	RCM_RESOURCE_INSTANCE_ID		disk_instance_id,
	_out_	XQUOTA_ID						*pQuota_id);
/*!<
\Description: Returns the quota-id (quota-type) of the specified disk-instance.
\Parameters: 
\- disk_instance_id : instance-id for the query.
\- pQuota_id		: the returned quota-id.
\Returns: X_OK when the specified disk instance was found, X_ERROR - otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DF_GetInstanceQuotaPartHandle(
	_in_	RCM_RESOURCE_INSTANCE_ID		disk_instance_id,
	_out_	XQUOTA_PART_HANDLE				*pQuota_part_handle);
/*!<
\Description: Returns the quota-part-handle of the specified disk-instance.
\Parameters: 
\- disk_instance_id : instance-id for the query.
\- pQuota_part_handle : the returned quota-part-handle.
\Returns: X_OK when the specified disk instance was found, X_ERROR - otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DF_GetActiveInstancesForQuota(
	_in_	XQUOTA_ID					quota_type,
	_out_	RCM_RESOURCE_INSTANCE_ID	*p_disk_ids_array,
	_out_	int							*num_instances);
/*!<
\Description: Returns disk-instances which belongs to the specified quota-type, and are currently enabled.
\Parameters: 
\- quota_type : NETWORK/USER quota.
\- p_disk_ids_array : pointer to array of instance-ids returned by the function (array size should be at least MAX_DISK_INSTANCES).
\- num_instances : number of instances returned in p_disk_ids_array;
\Returns: X_OK if no error occurred (even if num_instances is 0), X_ERROR - otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DF_GetDiskInstance_CreateIfNotExist(
	_in_	XQUOTA_ID					quota_type,
	_in_	XUCHAR						*disk_label,
	_out_	RCM_RESOURCE_INSTANCE_ID	*p_instance_id);
/*!<
\Description: Returns disk-instance-id according to quota-type and disk-label. If no such instance exists, this function crates
\ a new instance with the specified params and returns its id. 
\ This function can be called when a stored recording job requires 
\ resources after reboot, and its attached disk is not yet initialized by RCM (i.e. not connected yet).
\Parameters: 
\- quota_type : NETWORK/USER quota.
\- disk_label : disk-label string.
\- p_instance_id : the id of the corresponding disk-instance.
\Returns: X_OK if no error occurred (even if num_instances is 0), X_ERROR - otherwise.
\*===========================================================================*/
/*===========================================================================*/


PUBFUNC XSTATUS DF_GetInstanceCapability(
	_in_	RCM_RESOURCE_INSTANCE_ID		disk_instance_id,
	_out_	DISK_CAPABILITY_FLAG			*pCapabilityFlag);
/*!<
\Description: Returns disk instance capabilityFlag for the disk_instance_id
\ \Parameters: 
\- disk_instance_id : disk instance id.
\- pCapabilityFlag : capability of the disk.
\Returns: X_OK if no error occurred (even if num_instances is 0), X_ERROR - otherwise.
\*===========================================================================*/
/*===========================================================================*/


#endif	/*_DISK_RESOURCE_FACTORY_H_*/
