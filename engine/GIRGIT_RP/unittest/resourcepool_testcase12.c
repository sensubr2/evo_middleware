/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Resource Pool                                     *
*  Task/Module Name    :  Resource Pool                                    *
*  File Name           :  resourcepool_testcase12.c                                 *
*  Author              :  Pranay J                                    *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. Clear Case for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/
#include <string.h>

#include "resourcepool.h"

#ifdef FEATURE_RP_UNITTEST

/*Create Multiple RPs and Destroy them*/
STATUS ResourcePool_TestCase12(void)
{
	STATUS status = ERROR;
	RESOURCE_POOL_HANDLE resourcepool_handle1 = INVALID_RESOURCE_POOL_HANDLE;
	RESOURCE_POOL_HANDLE resourcepool_handle2 = INVALID_RESOURCE_POOL_HANDLE;
	RESOURCE_POOL_HANDLE resourcepool_handle3 = INVALID_RESOURCE_POOL_HANDLE;
	RESOURCE_POOL_HANDLE resourcepool_handle4 = INVALID_RESOURCE_POOL_HANDLE;
	RESOURCE_POOL_HANDLE resourcepool_handle5 = INVALID_RESOURCE_POOL_HANDLE;
	UBYTE rp_count = 0;
	UBYTE resource[] = "test custom resource"; 
	UBYTE* resource_data = NULL;
	ULONG size = MAX_RESOURCE_DATA_SIZE;
	ULONG resource_id = 1;

	status = RPAPICreateResourcePool(RESOURCE_POOL_TYPE_RESOURCES, &resourcepool_handle1);
	status |= RPAPICreateResourcePool(RESOURCE_POOL_TYPE_RESOURCES, &resourcepool_handle2);
	status |= RPAPICreateResourcePool(RESOURCE_POOL_TYPE_RESOURCES, &resourcepool_handle3);
	status |= RPAPICreateResourcePool(RESOURCE_POOL_TYPE_RESOURCES, &resourcepool_handle4);
	status |= RPAPICreateResourcePool(RESOURCE_POOL_TYPE_RESOURCES, &resourcepool_handle5);

	if(status == OK)
	{
		rp_count |= RPAPIGetResourcePoolCount();
		if(rp_count >= 5)
		{
			status = RPAPIAddResource(resourcepool_handle3, RESOURCE_SCHEMA_CUSTOM, resource_id, sizeof(resource), resource);
			status = RPAPIGetResourceData(resourcepool_handle3, RESOURCE_SCHEMA_CUSTOM, resource_id, 0, &resource_data, &size);
			
			if((status == OK)&&
				(strcmp(resource_data,resource) != 0))
			{
				status = ERROR;
			}
		}
		else
		{
			status = ERROR;
		}
	}

	status |= RPAPIDestroyResourcePool(resourcepool_handle1);
	status |= RPAPIDestroyResourcePool(resourcepool_handle2);
	status |= RPAPIDestroyResourcePool(resourcepool_handle3);
	status |= RPAPIDestroyResourcePool(resourcepool_handle4);
	status |= RPAPIDestroyResourcePool(resourcepool_handle5);
	
	return status;
}

#endif

