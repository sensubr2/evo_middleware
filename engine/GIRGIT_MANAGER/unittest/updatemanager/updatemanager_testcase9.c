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
*  File Name           :  updatemanager_testcase10.c                                 *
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
#include "gimadapter.h"
#include "girgitcontrol.h"
#include "resourcepool.h"
#include "loaderfactory.h"
#include "persistencecontroller.h"
#include "girgitmanager.h"
#include "updatemanager.h"

static void girgitUpdateHandler(_in_ ULONG updateID)
{
	GiM_STATUS status = GiM_ERROR;
    
    status = GiMAPIGirgitManagerLoadUpdate(updateID);
    if(status != GiM_OK)
    {
	    Notify_GiM_TestCase_Status(GiM_UPDATE_MANAGER_TEST_CASE_ID_9, GiM_TEST_CASE_PASS);
    }
    GiMAPIGirgitManagerRegisterGirgitUpdateHandler(NULL);
}
STATUS
    UpdateManager_TestCase9()
{
    GiM_STATUS status = GiM_OK;
    static ULONG          file_version       = 0x00010900;
	UBYTE                *emm_data           = NULL;
	ULONG                 emm_data_size;

	GIRGITMANAGER_NotifyThemeCatalogLoaderStatus(GiM_INVALID_HANDLE,0,0,0);
	GIRGITMANAGER_NotifyUpdate(GiM_INVALID_HANDLE);
	status |= GiMAPIGirgitManagerChangeUpdateMode(GiM_INVALID_HANDLE,0);
	status |= GiMAPIGirgitManagerGetResourcePool(NULL);
	status |= GiMAPIGirgitManagerGetThemeCatalog(NULL);
    status |= GiMAPIGirgitManagerHandleHouseKeepingActivity(NULL);
	status |= GiMAPIGirgitManagerIsTunerRequiredForActivity(NULL);
	status |= GiMAPIGirgitManagerLoadUpdate(GiM_INVALID_HANDLE);
	status |= GiMAPIGirgitManagerUnLoadUpdate(GiM_INVALID_HANDLE);
    status |= UPDATEMANAGER_HandlePendingUpdates();
    status |= UPDATEMANAGER_LoadPersistedUpdates(NULL);
    
    if(status != GiM_OK)
    {
    	GiMAPIGirgitManagerRegisterGirgitUpdateHandler(girgitUpdateHandler);
        GiMUT_getControlFileData(&emm_data, &emm_data_size);
        emm_data[36] = GIRGIT_LOCATE_MODE_BAT;
	    GiMUT_getEMMData(GIRGIT_ACTION_LOAD_DU, GIRGIT_PROJECT_BASE_DU, file_version, emm_data);
	    GiM_SendSelfEvent(GiM_EV_GIRGIT_EMM, emm_data, emm_data_size);
	    GiM_Free(&emm_data);
    }
	return 60000;
}