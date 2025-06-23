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
*  File Name           :  resourcepool_testcase17.c                                 *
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

/*Add a Resource Pack, Destroy an Invalid Resource Pack, Now try to get original Resource Pack Data*/
STATUS ResourcePool_TestCase17(void)
{
	STATUS status = ERROR;
	RESOURCE_POOL_HANDLE resourcepool_handle = INVALID_RESOURCE_POOL_HANDLE;
	RESOURCE_PACK_HANDLE resource_pack_handle = INVALID_RESOURCE_PACK_HANDLE;
	RESOURCE_PACK_HANDLE invalid_resource_pack_handle = INVALID_RESOURCE_PACK_HANDLE;
	UBYTE resource_file_data[] = "test resource file"; 
	ULONG file_data_size = 0;
	UBYTE* resource_pack_data = NULL;

	status = RPAPICreateResourcePool(RESOURCE_POOL_TYPE_RESOURCE_PACKS, &resourcepool_handle);

	if(status == OK)
	{
		file_data_size = sizeof(resource_file_data);
		status = RPAPICreateResourcePack(resourcepool_handle, RESOURCE_SCHEMA_GIRGIT_STRING, resource_file_data, file_data_size, &resource_pack_handle);
		if((status == OK)
			&&(resource_pack_handle != INVALID_RESOURCE_PACK_HANDLE))
		{
			status = RPAPIDestroyResourcePack(resourcepool_handle, invalid_resource_pack_handle);

			if(status == ERROR)
			{
				status = RPAPIGetDataFromResourcePack(resourcepool_handle, resource_pack_handle, &resource_pack_data, &file_data_size);

				if((status == OK)&&
					((strcmp(resource_pack_data,resource_file_data) != 0)||(file_data_size != sizeof(resource_file_data))))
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


