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
*  File Name           :  updatemanager_testcase2.c                                 *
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
#include "apievent.h"


#include "memcfg.h"

#include "gimtypes.h"
#include "gimadapter.h"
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

/************Handling TDT ***************/

static GirgitResourcePoolStatusHandler_TestCase(_in_ int resPoolStatus)
{
	if(GIRGIT_RP_READY == resPoolStatus)
	{
        if(GIRGITMANAGER_GetTDTStatus() == TDT_PROCESSED_OK)
        {
            Notify_GiM_TestCase_Status(GiM_UPDATE_MANAGER_TEST_CASE_ID_2, GiM_TEST_CASE_PASS);
        }
        else
        {
            Notify_GiM_TestCase_Status(GiM_UPDATE_MANAGER_TEST_CASE_ID_2, GiM_TEST_CASE_FAIL);
        }
	}
}

STATUS
    UpdateManager_TestCase2()
{
	STATUS status = GiM_ERROR;
    RESOURCE_POOL_HANDLE resource_pool_handle;
    static ULONG          file_version       = 0x00010100;
    UBYTE                *emm_data           = NULL;
	ULONG                 emm_data_size;

	GiM_DBG(("UpdateManager_TestCase2"));
    status = GiMAPIGirgitManagerGetResourcePool(&resource_pool_handle);
	if(status == GiM_OK)
	{
#ifdef WIN32
        GiMUT_getControlFileData(&emm_data, &emm_data_size);
        emm_data[8] = GIRGIT_UPDATE_MODE_STANDBY;
        GiMUT_getEMMData(GIRGIT_ACTION_LOAD_DU, GIRGIT_PROJECT_BASE_DU, file_version, emm_data);

        status = HandleGirgitEvent(0x0006100F, emm_data);

        status = GiM_Free(&emm_data);

        HandleGirgitEvent(EV_NEW_TDT_SUB_TABLE,123);

        if(GIRGITMANAGER_GetTDTStatus() == TDT_PROCESSED_OK)
        {
            Notify_GiM_TestCase_Status(GiM_UPDATE_MANAGER_TEST_CASE_ID_2, GiM_TEST_CASE_PASS);
        }
        else if(GIRGITMANAGER_GetTDTStatus() == TDT_PENDING)
        {
           GiMAPIGirgitManagerRegisterGirgitResourcePoolStatusHandler(GirgitResourcePoolStatusHandler_TestCase);
        }
        else
        {
            Notify_GiM_TestCase_Status(GiM_UPDATE_MANAGER_TEST_CASE_ID_2, GiM_TEST_CASE_FAIL);
        }

#else
		Notify_GiM_TestCase_Status(GiM_UPDATE_MANAGER_TEST_CASE_ID_2, GiM_TEST_CASE_PASS);
#endif
	}
	else
	{
		status = GiM_ERROR;
	}

	GiM_DBG(("UpdateManager_TestCase2 Return status::0x%x",status));
	return status;
}

