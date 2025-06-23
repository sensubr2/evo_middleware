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
*  File Name           :  updatemanager_testcase4.c                                 *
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
#include "gimutil.h"
#include "nativeunittest.h"
#include "GiMUnitTest.h"
#include "gimadapter.h"
#include "girgitmanager.h"
#include "girgitcontrol.h"
#include "resourcepool.h"
#include "loaderfactory.h"
#include "gimadapter.h"
#include "persistencecontroller.h"
#include "girgitmanager.h"
#include "updatemanager.h"

/************ Language Change ***************/
static GiM_STATUS GirgitPerformLanguageChange_TestCase4();
static void girgitHouseKeepingLoaderStatusHandler(_in_ ULONG loader_handle, _in_ int status);

STATUS
UpdateManager_TestCase4()
{
	STATUS   status  = GiM_ERROR;
    RESOURCE_POOL_HANDLE resource_pool_handle;

	GiM_DBG(("UpdateManager_TestCase4"));
	status = GiMAPIGirgitManagerGetResourcePool(&resource_pool_handle);

    if(status == GiM_OK)
	{
		status = GirgitPerformLanguageChange_TestCase4();
	}
	else
	{
		status = GiM_ERROR;
	}

	GiM_DBG(("UpdateManager_TestCase4 Return status::0x%x",status));
    return status;
}

static GiM_STATUS GirgitPerformLanguageChange_TestCase4()
{
	GiM_STATUS            status            = GiM_ERROR;
	HOUSEKEEPING_ACTIVITY hActivity         = {0};
	
	hActivity.activity_handle = GiMUtil_GenerateHandle();
	hActivity.activity        = GIRGIT_HOUSEKEEPING_ACTIVITY_LANGUAGE_CHANGE;
    hActivity.value.language.lang[0] = 'r';
    hActivity.value.language.lang[1] = 'u';
    hActivity.value.language.lang[2] = 's';

	status = GiMAPIGirgitManagerHandleHouseKeepingActivity(&hActivity);

	if(status == GiM_OK)
	{
		/* Same Language */
		status = GiMAPIGirgitManagerHandleHouseKeepingActivity(&hActivity);

		if(status ==  GiM_ERROR)
				Notify_GiM_TestCase_Status(GiM_UPDATE_MANAGER_TEST_CASE_ID_4, GiM_TEST_CASE_PASS);
		
		else
			Notify_GiM_TestCase_Status(GiM_UPDATE_MANAGER_TEST_CASE_ID_4, GiM_TEST_CASE_FAIL);
		
	}
	
	else if(status == GiM_ASYNCHRONOUS)
	{
		GiMAPIGirgitManagerRegisterHouseKeepingLoaderStatusHandler(girgitHouseKeepingLoaderStatusHandler);
		status = 60000;
	}
	else
	{
		Notify_GiM_TestCase_Status(GiM_UPDATE_MANAGER_TEST_CASE_ID_4, GiM_TEST_CASE_FAIL);
	}
	return status;
}


static void girgitHouseKeepingLoaderStatusHandler(_in_ ULONG loader_handle, _in_ int status)
{
	HOUSEKEEPING_ACTIVITY hActivity         = {0};
	
	hActivity.activity_handle = GiMUtil_GenerateHandle();
	hActivity.activity        = GIRGIT_HOUSEKEEPING_ACTIVITY_LANGUAGE_CHANGE;
    hActivity.value.language.lang[0] = 'r';
    hActivity.value.language.lang[1] = 'u';
    hActivity.value.language.lang[2] = 's';

	if(status != GiM_OK )
	{
			Notify_GiM_TestCase_Status(GiM_UPDATE_MANAGER_TEST_CASE_ID_4, GiM_TEST_CASE_FAIL);
	}
	
	else
	{	
		/* Try to load same language */
		status = GiMAPIGirgitManagerHandleHouseKeepingActivity(&hActivity);
		if(status ==  GiM_ERROR)
		{
				Notify_GiM_TestCase_Status(GiM_UPDATE_MANAGER_TEST_CASE_ID_4, GiM_TEST_CASE_PASS);
		}
		else
		{
				Notify_GiM_TestCase_Status(GiM_UPDATE_MANAGER_TEST_CASE_ID_4, GiM_TEST_CASE_FAIL);
		}
	}
}

	