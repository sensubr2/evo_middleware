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
*  File Name           :  TriggerHandlerUT12.c                                *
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

GiM_STATUS TRIGGERHANDLER_callback_load12(_in_ E_GiM_TRIGGER_ACTION trigger_action,
						  _in_ TRIGGER_CONTROL     *trigger_control)
{
	GiM_STATUS status = GiM_ERROR;
	/* Do nothing */
	return status;
}

STATUS
    TRIGGERHANDLERUT_TestCase12(void)
{
    STATUS  status          = GiM_ERROR;
    ULONG   client_id       = -1;
    UBYTE   pending_updates = 0;
	E_GiM_TRIGGER_ACTION trigger_action     = E_GiM_TRIGGER_ACTION_DU;
	USHORT                test_case_status = GiM_TEST_CASE_FAIL;

	GiM_DBG(("TRIGGERHANDLERUT_TestCase12"));
    //status = TRIGGERHANDLER_Init();
	status = TRIGGERHANDLER_RegisterClient(&client_id);
	status |= TRIGGERHANDLER_RegisterTrigger(client_id, TRIGGERHANDLER_callback_load12, E_GiM_TRIGGER_ACTION_DU);
    status |= TRIGGERHANDLER_GetNumberOfPendingUpdates(client_id, trigger_action, &pending_updates);
    if(status == GiM_OK)
    {
		status = TRIGGERHANDLER_UnRegisterTrigger(E_GiM_TRIGGER_ACTION_DU, client_id);
		status |= TRIGGERHANDLER_UnRegisterClient(client_id);
		TRIGGERHANDLER_UnInit();
		if(GiM_OK == status)
		{
			test_case_status = GiM_TEST_CASE_PASS;
		}
	}
	GiM_DBG(("TRIGGERHANDLERUT_TestCase12 Return status::0x%x",test_case_status));
	return test_case_status;
}


