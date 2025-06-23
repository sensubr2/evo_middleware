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
*  File Name           :  updatemanager_testcase3.c                                 *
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
#include "resourcepool.h"
#include "girgitmanager.h"
#include "girgitcontrol.h"
#include "loaderfactory.h"
#include "gimadapter.h"
#include "persistencecontroller.h"
#include "girgitmanager.h"
#include "updatemanager.h"

/************ Resolution Change ***************/
static GiM_STATUS girgitPerformResolutionChange(E_GiM_RESOLUTION resolution_to_be_modified);
static void girgitHouseKeepingLoaderStatusHandler(_in_ ULONG loader_handle, _in_ int status);
static void updateManager_NotifyResult(USHORT testcaseStatus);

STATUS UpdateManager_TestCase3()
{
	STATUS status = GiM_ERROR;
    RESOURCE_POOL_HANDLE resource_pool_handle;

	GiM_DBG(("UpdateManager_TestCase3"));
	status = GiMAPIGirgitManagerGetResourcePool(&resource_pool_handle);

	if(status == GiM_OK)
	{
		status = girgitPerformResolutionChange(0x00000006);
	}
	else
	{
		status = GiM_ERROR;
	}
	GiM_DBG(("UpdateManager_TestCase3 Return status::0x%x",status));
	return status;
}

static GiM_STATUS girgitPerformResolutionChange(E_GiM_RESOLUTION resolution_to_be_modified)
{
	GiM_STATUS            status            = GiM_ERROR;
	HOUSEKEEPING_ACTIVITY hActivity         = {0};

	hActivity.activity_handle  = GiMUtil_GenerateHandle();
	hActivity.activity         = GIRGIT_HOUSEKEEPING_ACTIVITY_RESOLUTION_CHANGE;
	hActivity.value.resolution = (ULONG)resolution_to_be_modified;

	status = GiMAPIGirgitManagerHandleHouseKeepingActivity(&hActivity);

    if(status == GiM_OK)
	{
		updateManager_NotifyResult(GiM_TEST_CASE_PASS);
	}
	else if(status == GiM_ASYNCHRONOUS)
	{
        GiMAPIGirgitManagerRegisterHouseKeepingLoaderStatusHandler(girgitHouseKeepingLoaderStatusHandler);
		status = 30000;
	}
    else
	{
		updateManager_NotifyResult(GiM_TEST_CASE_FAIL);
	}
	return status;
}


static void girgitHouseKeepingLoaderStatusHandler(_in_ ULONG loader_handle, _in_ int status)
{
	if(0 == status)
	{
        updateManager_NotifyResult(GiM_TEST_CASE_PASS);
	}
    else
    {
        updateManager_NotifyResult(GiM_TEST_CASE_FAIL);
    }
}


static void updateManager_NotifyResult(USHORT testcaseStatus)
{
    GiMAPIGirgitManagerRegisterHouseKeepingLoaderStatusHandler(NULL);
    Notify_GiM_TestCase_Status(GiM_UPDATE_MANAGER_TEST_CASE_ID_3, testcaseStatus);
}

