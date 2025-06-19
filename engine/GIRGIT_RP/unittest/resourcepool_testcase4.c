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
*  File Name           :  resourcepool_testcase4.c                                 *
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

/*Flush All Girgit resources, Custom resources should be present*/
STATUS ResourcePool_TestCase4(void)
{
	STATUS status = ERROR;
	RESOURCE_POOL_HANDLE resourcepool_handle = INVALID_RESOURCE_POOL_HANDLE;
	ULONG string_resource_id = 1;
	ULONG custom_resource_id = 2;
	UBYTE string_resource[] = "test string"; 
	UBYTE custom_resource[] ="test cutom resource";
	UBYTE* resource_data = NULL;
	ULONG size = MAX_RESOURCE_DATA_SIZE;

	status = RPAPICreateResourcePool(RESOURCE_POOL_TYPE_RESOURCES, &resourcepool_handle);

	if(status == OK)
	{
		status = RPAPIAddResource(resourcepool_handle, RESOURCE_SCHEMA_GIRGIT_STRING , string_resource_id, sizeof(string_resource), string_resource);
		status |= RPAPIAddResource(resourcepool_handle, RESOURCE_SCHEMA_CUSTOM , custom_resource_id, sizeof(custom_resource), custom_resource);
	}

	if(status == OK)
	{
		status = RPAPIFlushResourcePool(resourcepool_handle, RESOURCE_SCHEMA_FILTER_GIRGIT_ALL);
		
		if(status == OK)
		{
			status = RPAPIGetResourceData(resourcepool_handle, RESOURCE_SCHEMA_CUSTOM, custom_resource_id, 0, &resource_data, &size);
			if((status == OK)&&
				(strcmp(resource_data,custom_resource) == 0))
			{
				status = RPAPIGetResourceData(resourcepool_handle, RESOURCE_SCHEMA_GIRGIT_STRING, string_resource_id, 0, &resource_data, &size);
				if(status == ERROR)
				{
					status = OK;
				}
				else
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

