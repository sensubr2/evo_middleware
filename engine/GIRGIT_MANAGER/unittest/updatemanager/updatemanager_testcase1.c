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
*  File Name           :  updatemanager_testcase1.c                                 *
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
/*#include "system.h"*/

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

/************ Coming out of Standby ***************/
STATUS
    UpdateManager_TestCase1()
{
	STATUS status = GiM_ERROR;
    RESOURCE_POOL_HANDLE resource_pool_handle;

	GiM_DBG(("UpdateManager_TestCase1"));
	status = GiMAPIGirgitManagerGetResourcePool(&resource_pool_handle);
	if(status == GiM_OK)
	{
		Notify_GiM_TestCase_Status(GiM_UPDATE_MANAGER_TEST_CASE_ID_1, GiM_TEST_CASE_PASS);
	}
	else
	{
		status = GiM_ERROR;
	}

	GiM_DBG(("UpdateManager_TestCase1 Return status::0x%x",status));
	return status;
}




