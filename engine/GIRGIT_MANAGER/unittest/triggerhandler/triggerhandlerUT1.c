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
*  Task/Module Name    :  Trigger Handler                                     *
*  File Name           :  TriggerHandlerUT1.c                                 *
*  Author              :  Gokulakrishnan R                                    *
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
#include "gimtypes.h"
#include "gimadapter.h"
#include "nativeunittest.h"
#include "GiMUnitTest.h"

#include "girgitcontrol.h"
#include "triggerhandler.h"
#include "resourcepool.h"
#include "loaderfactory.h"
#include "persistencecontroller.h"
#include "girgitmanager.h"
#include "updatemanager.h"

#include "triggerhandlerUT.h"

STATUS
    TRIGGERHANDLERUT_TestCase1()
{
    STATUS status           = GiM_ERROR;
	USHORT  test_case_status = GiM_TEST_CASE_FAIL;
	
    /* Initialise trigger handler  - success case */

	GiM_DBG(("TRIGGERHANDLERUT_TestCase1::Initialise trigger handler"));
	
	status = TRIGGERHANDLER_Init();

	TRIGGERHANDLER_UnInit();
	if(GiM_OK == status)
	{
		test_case_status = GiM_TEST_CASE_PASS;
	}
    Notify_GiM_TestCase_Status(GiM_TRIGGER_HANDLER_TEST_CASE_ID_1,test_case_status);
	return test_case_status;
}

