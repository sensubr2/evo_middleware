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
*  File Name           :  skinscheduler_testcase6.c                                *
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
/* (Load Base -> Du -> Derived Theme -> Targeted DU) -> Load Derived Theme 2 */ 
/**********************************************************************************/
GiM_STATUS
    SkinScheduler_TestCase6(void)
{
	GiM_STATUS status = GiM_ERROR;
	ULONG loader_handles[4] = {GiM_INVALID_HANDLE};
	UPDATE_LIST updates = {0};
	UPDATE update = {0};
	ULONG girgit_action = GIRGIT_ACTION_INVALID;
	ULONG scheduled_loaders_list[MAX_NUM_LOADERS] ={GiM_INVALID_HANDLE};
	UBYTE iterator = 0;
	ULONG skin_category = SKIN_BASE_THEME;

	SkinScheduler_TestCase_DeleteAllTempLoaders();
	
	/* Create Loaders and Schedule Updates */
	updates.update_list = &update;

	status = SkinScheduler_TestCase_CreateTempLoader(TEST_LOADER_TYPE1,SKIN_BASE_DU, GIRGIT_ACTION_LOAD_DU, LOADER_STATE_SUCCESS, &(loader_handles[0]));
	status |= SkinScheduler_TestCase_CreateTempLoader(TEST_LOADER_TYPE1,SKIN_DERIVED_THEME, GIRGIT_ACTION_LOAD_THEME, LOADER_STATE_SUCCESS, &(loader_handles[1]));
	status |= SkinScheduler_TestCase_CreateTempLoader(TEST_LOADER_TYPE1,SKIN_TARGETED_DU, GIRGIT_ACTION_LOAD_DU, LOADER_STATE_SUCCESS, &(loader_handles[2]));
	
	status |= SkinScheduler_TestCase_CreateTempLoader(TEST_LOADER_TYPE2,SKIN_DERIVED_THEME, GIRGIT_ACTION_LOAD_THEME, LOADER_STATE_NONE, &(loader_handles[3]));
	if(status == GiM_OK)
	{
		updates.update_list->data.update_handle = loader_handles[3];
		updates.update_list->action = ACTION_LOAD;
		updates.size++;
	}
	
	if(status == GiM_OK)
	{
		status = SKINSCHEDULER_ScheduleUpdates(&updates, scheduled_loaders_list);
		if(status == GiM_OK)
		{
			/* Check Schedule */
			LOADERFACTORY_GetLoaderProperty(scheduled_loaders_list[iterator], LOADER_PROPERTY_GIRGIT_ACTION, &girgit_action);
			if((girgit_action != GIRGIT_ACTION_REMOVE_THEME) ||(scheduled_loaders_list[iterator++] != loader_handles[1]))
			{
				status = GiM_ERROR;
			}
			
			LOADERFACTORY_GetLoaderProperty(scheduled_loaders_list[iterator], LOADER_PROPERTY_GIRGIT_ACTION, &girgit_action);
			if((girgit_action != GIRGIT_ACTION_REMOVE_DU) ||(scheduled_loaders_list[iterator++] != loader_handles[2]))
			{
				status = GiM_ERROR;
			}
			
			LOADERFACTORY_GetLoaderProperty(scheduled_loaders_list[iterator], LOADER_PROPERTY_GIRGIT_ACTION, &girgit_action);
			LOADERFACTORY_GetLoaderProperty(scheduled_loaders_list[iterator++], LOADER_PROPERTY_SKIN_CATEGORY, &skin_category);
			if((girgit_action != GIRGIT_ACTION_LOAD_THEME) ||(skin_category != SKIN_BASE_THEME))
			{
				status = GiM_ERROR;
			}

			LOADERFACTORY_GetLoaderProperty(scheduled_loaders_list[iterator], LOADER_PROPERTY_GIRGIT_ACTION, &girgit_action);
			if((girgit_action != GIRGIT_ACTION_LOAD_DU) ||(scheduled_loaders_list[iterator++] != loader_handles[0]))
			{
				status = GiM_ERROR;
			}

			LOADERFACTORY_GetLoaderProperty(scheduled_loaders_list[iterator], LOADER_PROPERTY_GIRGIT_ACTION, &girgit_action);
			if((girgit_action != GIRGIT_ACTION_LOAD_THEME) ||(scheduled_loaders_list[iterator++] != loader_handles[3]))
			{
				status = GiM_ERROR;
			}

			if(scheduled_loaders_list[iterator] != GiM_INVALID_HANDLE)
			{
				status = GiM_ERROR;
			}
		}
	}

	SkinScheduler_TestCase_DeleteAllTempLoaders();
	
	return status;
}




