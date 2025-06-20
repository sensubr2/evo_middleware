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
*  File Name           :  skinscheduler_testcase8.c                                *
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
/* (Base -> DU1 ) -> Load DU1 */ 
/**********************************************************************************/
GiM_STATUS
    SkinScheduler_TestCase8(void)
{
	GiM_STATUS status = GiM_ERROR;
	ULONG loader_handle = GiM_INVALID_HANDLE;
	UPDATE_LIST updates = {0};
	UPDATE update = {0};
	ULONG girgit_action = GIRGIT_ACTION_INVALID;
	ULONG scheduled_loaders_list[MAX_NUM_LOADERS] ={GiM_INVALID_HANDLE};

	SkinScheduler_TestCase_DeleteAllTempLoaders();
	
	/* Create Loaders and Schedule Updates */
	updates.update_list = &update;

	status = SkinScheduler_TestCase_CreateTempLoader(TEST_LOADER_TYPE1,SKIN_BASE_DU, GIRGIT_ACTION_LOAD_DU, LOADER_STATE_SUCCESS, &loader_handle);
	if(status == GiM_OK)
	{
		updates.update_list->data.update_handle = loader_handle;
		updates.update_list->action = ACTION_LOAD;
		updates.size++;

		status = SKINSCHEDULER_ScheduleUpdates(&updates, scheduled_loaders_list);
		if(status == GiM_OK)
		{
			status = GiM_ERROR;
		}
		else
		{
			status = GiM_OK;
		}
	}

	SkinScheduler_TestCase_DeleteAllTempLoaders();
	
	return status;
}



