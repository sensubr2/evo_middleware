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
*  Project Name        :  Girgit Manager                                      *
*  Task/Module Name    :                                      *
*  File Name           :  skinscheduler_testcase1.c                                *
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
#include "type.h"
#include "apitype.h"

#include "memcfg.h"

#include "gimtypes.h"
#include "nativeunittest.h"
#include "GiMUnitTest.h"
#include "gimadapter.h"

#include "girgitcontrol.h"
#include "resourcepool.h"
#include "loaderfactory.h"
#include "persistencecontroller.h"
#include "girgitmanager.h"
#include "updatemanager.h"
#include "skinscheduler.h"
#include "skinscheduler_testcase.h"

extern GiM_STATUS SkinScheduler_TestCase_CreateTempLoader(_in_ E_GiM_TEST_LOADER_TYPE type,_in_ E_GiM_SKIN_CATEGORY skin_category, _in_ E_GiM_GIRGIT_ACTION action, _in_ E_GiM_LOADER_STATE loader_state,_out_ ULONG* loader_handle);
extern void SkinScheduler_TestCase_DeleteAllTempLoaders(void);

/**********************************************************************************/
/* Du -> Derived Theme -> DU over Derived Theme */ 
/**********************************************************************************/
GiM_STATUS
    SkinScheduler_TestCase1(void)
{
	GiM_STATUS status = GiM_ERROR;
	ULONG loader_handles[3] = {GiM_INVALID_HANDLE};
	UPDATE_LIST updates = {0};
	UPDATE update_list[3] = {{0}};
	ULONG girgit_action = GIRGIT_ACTION_INVALID;
	ULONG scheduled_loaders_list[MAX_NUM_LOADERS] ={GiM_INVALID_HANDLE};
	UBYTE iterator = 0;
	USHORT test_case_status = GiM_TEST_CASE_FAIL;

	GiM_DBG(("SkinScheduler_TestCase1"));

	SkinScheduler_TestCase_DeleteAllTempLoaders();
	updates.update_list = update_list;

	status = SkinScheduler_TestCase_CreateTempLoader(TEST_LOADER_TYPE1,SKIN_BASE_DU, GIRGIT_ACTION_LOAD_DU, LOADER_STATE_NONE, &(loader_handles[0]));
	if(status == GiM_OK)
	{
		updates.update_list[iterator].data.update_handle = loader_handles[0];
		updates.update_list[iterator].action = ACTION_LOAD;
		updates.size = ++iterator;
	}

	status |= SkinScheduler_TestCase_CreateTempLoader(TEST_LOADER_TYPE1,SKIN_DERIVED_THEME, GIRGIT_ACTION_LOAD_THEME, LOADER_STATE_NONE, &(loader_handles[1]));
	if(status == GiM_OK)
	{
		updates.update_list[iterator].data.update_handle = loader_handles[1];
		updates.update_list[iterator].action = ACTION_LOAD;
		updates.size = ++iterator;
	}

	status |= SkinScheduler_TestCase_CreateTempLoader(TEST_LOADER_TYPE1,SKIN_TARGETED_DU, GIRGIT_ACTION_LOAD_DU, LOADER_STATE_NONE, &(loader_handles[2]));
	if(status == GiM_OK)
	{
		updates.update_list[iterator].data.update_handle = loader_handles[2];
		updates.update_list[iterator].action = ACTION_LOAD;
		updates.size = ++iterator;
	}

	GiM_DBG(("Update List contents are::"));

	for(iterator=0; iterator<updates.size; iterator++)
	{
		GiM_DBG(("UpdateList_Loader Handle:: 0x%x",updates.update_list[iterator].data.update_handle));
	}

	if(status == GiM_OK)
	{
		status = SKINSCHEDULER_ScheduleUpdates(&updates, scheduled_loaders_list);

		for(iterator=0; iterator<updates.size; iterator++)
		{
		GiM_DBG(("ScheduleUpdates_Loader Handle:: 0x%x",scheduled_loaders_list[iterator]));
		}

		if(status == GiM_OK)
		{
			/* Check Schedule */
			iterator = 0;
			
			LOADERFACTORY_GetLoaderProperty(scheduled_loaders_list[iterator], LOADER_PROPERTY_GIRGIT_ACTION, &girgit_action);
			if((girgit_action != GIRGIT_ACTION_LOAD_DU) ||(scheduled_loaders_list[iterator++] != loader_handles[0]))
			{
				status = GiM_ERROR;
			}

			LOADERFACTORY_GetLoaderProperty(scheduled_loaders_list[iterator], LOADER_PROPERTY_GIRGIT_ACTION, &girgit_action);
			if((girgit_action != GIRGIT_ACTION_LOAD_THEME) ||(scheduled_loaders_list[iterator++] != loader_handles[1]))
			{
				status = GiM_ERROR;
			}

			LOADERFACTORY_GetLoaderProperty(scheduled_loaders_list[iterator] , LOADER_PROPERTY_GIRGIT_ACTION, &girgit_action);
			if((girgit_action != GIRGIT_ACTION_LOAD_DU) ||(scheduled_loaders_list[iterator++] != loader_handles[2]))
			{
				status = GiM_ERROR;
			}

			if(scheduled_loaders_list[iterator] != GiM_INVALID_HANDLE)
			{
				status = GiM_ERROR;
			}

			if(GiM_OK == status)
			{
				test_case_status = GiM_TEST_CASE_PASS;
			}
		}
	}

	Notify_GiM_TestCase_Status(GiM_SKIN_SCHEDULER_TEST_CASE_ID_1, test_case_status);
	SkinScheduler_TestCase_DeleteAllTempLoaders();
	
	GiM_DBG(("SkinScheduler_TestCase1 Test_case_status:: 0x%x Return_status:: 0x%x",test_case_status,status));
	return status;
}


