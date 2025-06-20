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
*  File Name           :  resourcepool_testcase20.c                                 *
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

/* Resource parser is of three types
    1: No Iteration,  resources are Color, Animation Map
    2: One Iteration, resources are Screen, Image, Animation Scheme, URL, Style
    3: Two Iteration, resources are Font, String
*/

extern RP_STATUS Resourcepool_TestCase_LoadFile(UBYTE *file_name, UBYTE **data, ULONG *size);

/************ Parse Resource (Type One Iteration) URL file ***************/

STATUS ResourcePool_TestCase20()
{
	STATUS status = RP_ERROR;
	UBYTE *file_data = NULL; 
	ULONG file_size = 0;
	RESOURCE_POOL_HANDLE resourcepool_handle = 0;
	RESOURCE_PACK_HANDLE resource_pack_handle = INVALID_RESOURCE_PACK_HANDLE;

	/* Load a bin file */
	status = Resourcepool_TestCase_LoadFile("/0.bin", &file_data, &file_size);
	if ((RP_OK == status) && (file_data != NULL) && (file_size > 0))
	{
		if(RP_OK == RPAPICreateResourcePool(RESOURCE_POOL_TYPE_RESOURCE_PACKS,&resourcepool_handle))
		{        
			status = RPAPICreateResourcePack(resourcepool_handle, RESOURCE_SCHEMA_GIRGIT_URL, file_data, file_size, &resource_pack_handle);
			if((status == RP_OK) && (resource_pack_handle != INVALID_RESOURCE_PACK_HANDLE))
			{
				status = RPAPIAddResourcePack(resourcepool_handle, resource_pack_handle);
			}
			status |= RPAPIDestroyResourcePool(resourcepool_handle);
		}
	}
	else
	{
		/* Log printf("File not found / size 0 \n");*/
		status = RP_ERROR;
	}

	return status;
}

#endif




