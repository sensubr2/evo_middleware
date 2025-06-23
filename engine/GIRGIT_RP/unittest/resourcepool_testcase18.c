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
*  File Name           :  resourcepool_testcase18.c                                 *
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

/*Add Multiple Resource Pack and Get any Resource Pack Data */
STATUS ResourcePool_TestCase18(void)
{
	STATUS status = ERROR;
	RESOURCE_POOL_HANDLE resourcepool_handle = INVALID_RESOURCE_POOL_HANDLE;
	RESOURCE_PACK_HANDLE resource_pack_handle1 = INVALID_RESOURCE_PACK_HANDLE;
	RESOURCE_PACK_HANDLE resource_pack_handle2 = INVALID_RESOURCE_PACK_HANDLE;
	RESOURCE_PACK_HANDLE resource_pack_handle3 = INVALID_RESOURCE_PACK_HANDLE;
	RESOURCE_PACK_HANDLE resource_pack_handle4 = INVALID_RESOURCE_PACK_HANDLE;
	RESOURCE_PACK_HANDLE resource_pack_handle5 = INVALID_RESOURCE_PACK_HANDLE;
	UBYTE resource_file_data1[] = "test resource file1"; 
	UBYTE resource_file_data2[] = "test resource file2"; 
	UBYTE resource_file_data3[] = "test resource file3"; 
	UBYTE resource_file_data4[] = "test resource file4"; 
	UBYTE resource_file_data5[] = "test resource file5"; 
	ULONG file_data_size = 0;
	UBYTE* resource_pack_data = NULL;

	status = RPAPICreateResourcePool(RESOURCE_POOL_TYPE_RESOURCE_PACKS, &resourcepool_handle);

	if(status == OK)
	{
		file_data_size = sizeof(resource_file_data1);
		status = RPAPICreateResourcePack(resourcepool_handle, RESOURCE_SCHEMA_GIRGIT_STRING, resource_file_data1, file_data_size, &resource_pack_handle1);
		status |= RPAPICreateResourcePack(resourcepool_handle, RESOURCE_SCHEMA_GIRGIT_STRING, resource_file_data2, file_data_size, &resource_pack_handle2);
		status |= RPAPICreateResourcePack(resourcepool_handle, RESOURCE_SCHEMA_GIRGIT_STRING, resource_file_data3, file_data_size, &resource_pack_handle3);
		status |= RPAPICreateResourcePack(resourcepool_handle, RESOURCE_SCHEMA_GIRGIT_STRING, resource_file_data4, file_data_size, &resource_pack_handle4);
		status |= RPAPICreateResourcePack(resourcepool_handle, RESOURCE_SCHEMA_GIRGIT_STRING, resource_file_data5, file_data_size, &resource_pack_handle5);
		if(status == OK)
		{
			status = RPAPIGetDataFromResourcePack(resourcepool_handle, resource_pack_handle3, &resource_pack_data, &file_data_size);

			if((status == OK)&&
				((strcmp(resource_pack_data,resource_file_data3) != 0)||(file_data_size != sizeof(resource_file_data3))))
			{
				status = ERROR;
			}
		}
	}

	status |= RPAPIDestroyResourcePool(resourcepool_handle);
	
	return status;
}

#endif



