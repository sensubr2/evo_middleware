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
	GiMAPIGirgitManagerChangeUpdateMode(updateID,0);
	GiMAPIGirgitManagerGetThemeCatalog(NULL);
	GiMAPIGirgitManagerHandleHouseKeepingActivity(NULL);
	GiMAPIGirgitManagerIsTunerRequiredForActivity(NULL);
	GiMAPIGirgitManagerLoadUpdate(GiM_INVALID_HANDLE);
	GiMAPIGirgitManagerUnLoadUpdate(GiM_INVALID_HANDLE);
	GiMAPIGirgitManagerUnLoadUpdate(updateID);
    GiMAPIGirgitManagerRegisterGirgitUpdateHandler(NULL);
	Notify_GiM_TestCase_Status(GiM_UPDATE_MANAGER_TEST_CASE_ID_10, GiM_TEST_CASE_PASS);
}

STATUS
    UpdateManager_TestCase10()
{
	static ULONG          file_version       = 0x00010a00;
	UBYTE                *emm_data           = NULL;
	ULONG                 emm_data_size;

	GiMAPIGirgitManagerRegisterGirgitUpdateHandler(girgitUpdateHandler);

	GiMUT_getControlFileData(&emm_data, &emm_data_size);
    GiMUT_getEMMData(GIRGIT_ACTION_LOAD_DU, GIRGIT_PROJECT_BASE_DU, file_version, emm_data);
	GiM_SendSelfEvent(GiM_EV_GIRGIT_EMM, emm_data, emm_data_size);
	GiM_Free(&emm_data);


	return 15000;
}



