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
*  File Name           :  resourcepool_testcase7.c                                 *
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

/*Add a Resource, Remove an Invalid Resource and try to get the added resource*/
STATUS ResourcePool_TestCase7(void)
{
	STATUS status = ERROR;
	RESOURCE_POOL_HANDLE resourcepool_handle = INVALID_RESOURCE_POOL_HANDLE;
	ULONG resource_id = 1;
	ULONG invalid_resource_id = 2;
	UBYTE resource[] = "test string"; 
	UBYTE* resource_data = NULL;
	ULONG size = MAX_RESOURCE_DATA_SIZE;

	status = RPAPICreateResourcePool(RESOURCE_POOL_TYPE_RESOURCES, &resourcepool_handle);

	if(status == OK)
	{
		status = RPAPIAddResource(resourcepool_handle, RESOURCE_SCHEMA_GIRGIT_STRING , resource_id, sizeof(resource), resource);

		if(status == OK)
		{
			status = RPAPIRemoveResource(resourcepool_handle, RESOURCE_SCHEMA_GIRGIT_STRING, invalid_resource_id);
			
			if(status == ERROR)
			{
				status = RPAPIGetResourceData(resourcepool_handle, RESOURCE_SCHEMA_GIRGIT_STRING, resource_id, 0, &resource_data, &size);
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
	}
	
	status |= RPAPIDestroyResourcePool(resourcepool_handle);
	
	return status;
}

#endif

