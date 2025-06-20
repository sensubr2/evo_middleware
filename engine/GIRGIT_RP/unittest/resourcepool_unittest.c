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
*  File Name           :  resourcepool_unittest.c                                 *
*  Author              :  Pranay J                                    *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/
#include "resourcepool.h"
#include "nativeunittest.h"
#include "gimtypes.h"
#include "gimadapter.h"
#include "gimunittest.h"

#ifdef FEATURE_RP_UNITTEST

extern STATUS ResourcePool_TestCase1(void);
extern STATUS ResourcePool_TestCase2(void);
extern STATUS ResourcePool_TestCase3(void);
extern STATUS ResourcePool_TestCase4(void);
extern STATUS ResourcePool_TestCase5(void);
extern STATUS ResourcePool_TestCase6(void);
extern STATUS ResourcePool_TestCase7(void);
extern STATUS ResourcePool_TestCase8(void);
extern STATUS ResourcePool_TestCase9(void);
extern STATUS ResourcePool_TestCase10(void);
extern STATUS ResourcePool_TestCase11(void);
extern STATUS ResourcePool_TestCase12(void);
extern STATUS ResourcePool_TestCase13(void);
extern STATUS ResourcePool_TestCase14(void);
extern STATUS ResourcePool_TestCase15(void);
extern STATUS ResourcePool_TestCase16(void);
extern STATUS ResourcePool_TestCase17(void);
extern STATUS ResourcePool_TestCase18(void);
extern STATUS ResourcePool_TestCase19(void);
extern STATUS ResourcePool_TestCase20(void);
extern STATUS ResourcePool_TestCase21(void);

static BYTE teststringresourcefile[] = {0x03, 0x02};




STATUS
	ResourcePool_ExecuteTestCase(_in_ ULONG testcase_id)
{
	STATUS  status  = ERROR;

	switch(testcase_id)
	{
		case GiM_RESOURCE_POOL_TEST_CASE_ID_1:
			{
				status = ResourcePool_TestCase1();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_2:
			{
				status = ResourcePool_TestCase2();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_3:
			{
				status = ResourcePool_TestCase3();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_4:
			{
				status = ResourcePool_TestCase4();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_5:
			{
				status = ResourcePool_TestCase5();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_6:
			{
				status = ResourcePool_TestCase6();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_7:
			{
				status = ResourcePool_TestCase7();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_8:
			{
				status = ResourcePool_TestCase8();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_9:
			{
				status = ResourcePool_TestCase9();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_10:
			{
				status = ResourcePool_TestCase10();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_11:
			{
				status = ResourcePool_TestCase11();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_12:
			{
				status = ResourcePool_TestCase12();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_13:
			{
				status = ResourcePool_TestCase13();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_14:
			{
				status = ResourcePool_TestCase14();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_15:
			{
				status = ResourcePool_TestCase15();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_16:
			{
				status = ResourcePool_TestCase16();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_17:
			{
				status = ResourcePool_TestCase17();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_18:
			{
				status = ResourcePool_TestCase18();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_19:
			{
				status = ResourcePool_TestCase19();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_20:
			{
				status = ResourcePool_TestCase20();
			}
			break;

		case GiM_RESOURCE_POOL_TEST_CASE_ID_21:
			{
				status = ResourcePool_TestCase21();
			}
			break;

		default:
			break;
	}
	return status;
}

#endif

RP_STATUS Resourcepool_TestCase_LoadFile(UBYTE *file_name, UBYTE **data, ULONG *size)
{
	RP_STATUS  status      = RP_ERROR;
	RP_STATUS  ret_status  = RP_ERROR;
	GiM_FAT*    file_system = NULL;
	UBYTE       file_count  = 0; 
	BOOLEAN     same        = FALSE;

	status = GiM_GetFlashFileSystem(&file_system);

	// GiM_DBG(("loadFile : GiM_GetFlashFileSystem file_system =%s \t status =0x%x",file_system,status));

	if(status == GiM_OK)
	{
		/* Loop until to file system EOF */
		while((file_system != NULL)
		&& (file_system->filename != NULL)
		&& (file_name != NULL))
		{
			status = GiM_StrCmp((UBYTE*)&(file_system->filename[file_count]),(const UBYTE*)file_name,&same);

			if((status == GiM_OK) && (same == TRUE))
			{
				*data = (UBYTE*)(file_system->file_start);

				*size = file_system->file_length;
				ret_status = GiM_OK;                
				break;
			}            
			file_system++;
		}
	}
	return ret_status;
}


