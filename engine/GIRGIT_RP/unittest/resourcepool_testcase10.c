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
*  File Name           :  resourcepool_testcase10.c                                 *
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

/*Add Multiple Resources with same RID to different schema and Check resource count in a schema */
STATUS ResourcePool_TestCase10(void)
{
	STATUS status = ERROR;
	RESOURCE_POOL_HANDLE resourcepool_handle = INVALID_RESOURCE_POOL_HANDLE;
	ULONG resource_id = 1;
	UBYTE resource1[] = "test resource1"; 
	UBYTE resource2[] = "test resource2"; 
	UBYTE resource3[] = "test resource3"; 
	UBYTE resource4[] = "test resource4"; 
	UBYTE resource5[] = "test resource5"; 
	UBYTE* resource_data = NULL;
	ULONG size = MAX_RESOURCE_DATA_SIZE;
	ULONG resource_count = 0;

	status = RPAPICreateResourcePool(RESOURCE_POOL_TYPE_RESOURCES, &resourcepool_handle);

	if(status == OK)
	{
		status = RPAPIAddResource(resourcepool_handle, RESOURCE_SCHEMA_GIRGIT_URL, resource_id, sizeof(resource1), resource1);
		status |= RPAPIAddResource(resourcepool_handle, RESOURCE_SCHEMA_GIRGIT_FONT, resource_id, sizeof(resource2), resource2);
		status |= RPAPIAddResource(resourcepool_handle, RESOURCE_SCHEMA_GIRGIT_STRING, resource_id, sizeof(resource3), resource3);
		status |= RPAPIAddResource(resourcepool_handle, RESOURCE_SCHEMA_GIRGIT_IMAGE, resource_id, sizeof(resource4), resource4);
		status |= RPAPIAddResource(resourcepool_handle, RESOURCE_SCHEMA_CUSTOM, resource_id, sizeof(resource5), resource5);

		status |= RPAPIGetResourceCount(resourcepool_handle, RESOURCE_SCHEMA_FILTER_GIRGIT_STRING, &resource_count);
		if((status == OK)&&
			(resource_count == 1))
		{
			status = RPAPIGetResourceData(resourcepool_handle, RESOURCE_SCHEMA_GIRGIT_STRING, resource_id, 0, &resource_data, &size);

			if((status == OK)&&
				(strcmp(resource_data,resource3) != 0))
			{
				status = ERROR;
			}
		}
		else
		{
			status = ERROR;
		}
	}

	status |= RPAPIDestroyResourcePool(resourcepool_handle);
	
	return status;
}

#endif

