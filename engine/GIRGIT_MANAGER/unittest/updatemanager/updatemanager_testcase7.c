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
*  File Name           :  updatemanager_testcase7.c                                 *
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
#include "gimadapter.h"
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
#include "updatemanager_testcase.h"
#include "triggerhandler.h"

typedef enum
    _E_UM_TEST_CASE_7_STATUS
    {
    	UM_TEST_CASE_7_STATUS_NONE,
    	UM_TEST_CASE_7_STATUS_BASE_LOADED,
    	UM_TEST_CASE_7_STATUS_BDU_LOADED,
    	UM_TEST_CASE_7_STATUS_NEW_BDU_LOADED,
    	UM_TEST_CASE_7_STATUS_NEW_BDU_UNLOADED
    }E_UM_TEST_CASE_7_STATUS;


/**********************************************************************************/
/* (Load Base -> Load Du ) -> Load New DU */ 
/**********************************************************************************/

static BOOLEAN isThemeLoaded       = FALSE;
static BOOLEAN isDULoaded          = FALSE;

static void girgitUpdateHandler(_in_ ULONG updateID);
static void girgitSkinLoaderstatushandler(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status);
static void updateManager_NotifyResult(USHORT testcaseStatus);

GiM_STATUS
    UpdateManager_TestCase7()
{
	GiM_STATUS status = GiM_ERROR;
    RESOURCE_POOL_HANDLE resource_pool_handle;

	GiM_DBG(("UpdateManager_TestCase7"));
	GiMAPIGirgitManagerRegisterGirgitUpdateHandler(girgitUpdateHandler);
	GiMAPIGirgitManagerRegisterSkinLoaderStatusHandler(girgitSkinLoaderstatushandler);
	
	status = GiMAPIGirgitManagerGetResourcePool(&resource_pool_handle);
	if(status == GiM_OK)
	{
		girgitSkinLoaderstatushandler(123, 0, GiM_OK);
        status = 65535;
	}
	else
	{
		updateManager_NotifyResult(GiM_TEST_CASE_FAIL);
	}

	GiM_DBG(("UpdateManager_TestCase7 Return status::0x%x",status));	
	return status;
}

static void girgitUpdateHandler(_in_ ULONG updateID)
{
	GiM_STATUS status = GiM_ERROR;

	if(isDULoaded == FALSE)
	{
		status = GiMAPIGirgitManagerLoadUpdate(updateID);
	}
	else
	{
		status = GiMAPIGirgitManagerUnLoadUpdate(updateID);
	}

	if(status == GiM_ERROR)
	{
		updateManager_NotifyResult(GiM_TEST_CASE_FAIL);
	}
    else// if(status == GiM_OK)
    {
        //girgitSkinLoaderstatushandler(updateID, 0, GiM_OK);
    }
}

static void girgitSkinLoaderstatushandler(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status)
{
	GiM_LOADER      *loader             = NULL;
	static ULONG     file_version       = 0x00010700;
	UBYTE           *emm_data           = NULL;
	ULONG            emm_data_size;
	static int     current_status      = UM_TEST_CASE_7_STATUS_NONE;

	if(LOADER_STATE_SUCCESS == status || GiM_OK == status)
	{
		current_status++;		

		switch(current_status)
		{
			case UM_TEST_CASE_7_STATUS_BASE_LOADED:			
				file_version++;
                GiMUT_getControlFileData(&emm_data, &emm_data_size);
				GiMUT_getEMMData(GIRGIT_ACTION_LOAD_DU, GIRGIT_PROJECT_BASE_DU, file_version, emm_data);
				status = GiM_SendSelfEvent(GiM_EV_GIRGIT_EMM, emm_data, emm_data_size);
				status = GiM_Free(&emm_data);
			break;

			case UM_TEST_CASE_7_STATUS_BDU_LOADED:				
				file_version++;
                GiMUT_getControlFileData(&emm_data, &emm_data_size);
				GiMUT_getEMMData(GIRGIT_ACTION_LOAD_DU, GIRGIT_PROJECT_BASE_DU, file_version, emm_data);
				status = GiM_SendSelfEvent(GiM_EV_GIRGIT_EMM, emm_data, emm_data_size);
				status = GiM_Free(&emm_data);
			break;

			case UM_TEST_CASE_7_STATUS_NEW_BDU_LOADED:
				isDULoaded = TRUE;
                GiMUT_getControlFileData(&emm_data, &emm_data_size);
				GiMUT_getEMMData(GIRGIT_ACTION_REMOVE_DU, GIRGIT_PROJECT_BASE_DU, file_version, emm_data);
				status = GiM_SendSelfEvent(GiM_EV_GIRGIT_EMM, emm_data, emm_data_size);
				status = GiM_Free(&emm_data);
			break;

			case UM_TEST_CASE_7_STATUS_NEW_BDU_UNLOADED:
				updateManager_NotifyResult(GiM_TEST_CASE_PASS);
			break;
		}
	}
    else
    {
        updateManager_NotifyResult(GiM_TEST_CASE_FAIL);
    }
}

static void updateManager_NotifyResult(USHORT testcaseStatus)
{
    GiMAPIGirgitManagerRegisterGirgitUpdateHandler(NULL);
    GiMAPIGirgitManagerRegisterSkinLoaderStatusHandler(NULL);
    Notify_GiM_TestCase_Status(GiM_UPDATE_MANAGER_TEST_CASE_ID_7, testcaseStatus);
}
